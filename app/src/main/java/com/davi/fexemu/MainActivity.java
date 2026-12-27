package com.davi.fexemu;

import android.app.Activity;
import android.content.Intent;
import android.database.Cursor;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.net.Uri;
import android.os.Bundle;
import android.view.View;
import android.os.ParcelFileDescriptor;
import android.provider.OpenableColumns;
import android.view.Gravity;
import android.widget.Button;
import android.widget.FrameLayout;
import android.widget.HorizontalScrollView;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;
import org.json.JSONArray;
import org.json.JSONObject;
import java.util.ArrayList;
import java.io.File;

public final class MainActivity extends Activity {
    private static final int PICK_PKG=4101, PICK_BOOT=4102, PICK_COVER=4103, PICK_PKG_FOLDER=4104, PICK_PFS=4105;
    private static final int BG=Color.rgb(8,12,23), PANEL=Color.rgb(20,28,46);
    private static final int TEXT=Color.rgb(241,245,255), MUTED=Color.rgb(151,165,190);
    private static final int ACCENT=Color.rgb(104,132,255);
    private final ArrayList<Game> games=new ArrayList<>();
    private LinearLayout root, gameRow;
    private View libraryContent;
    private boolean gameTestScreen=false;
    private TextView selectedInfo, runtimeInfo, orbisInfo, performanceInfo;
    private PerformanceHud performanceHud;
    private boolean performanceHudVisible=true;
    private String coverTargetId="";
    private Uri pendingPkgExportUri;

    static { try { System.loadLibrary("fexemu"); } catch(Throwable ignored){} }
    private static native String nativeGetDiagnostics();
    private static native String nativeInitializeFexContext();
    private static native String nativeGetOrbisStatus();
    private static native String nativeInspectOrbisFd(int fd);
    private static native String nativeLaunchGameFd(int fd);

    private static final class Game {
        String uri,name,title,titleId,contentId,coverUri;
        Game(String u,String n){uri=u;name=n;title=n;titleId="";contentId="";coverUri="";}
        JSONObject toJson() throws Exception {
            JSONObject o=new JSONObject(); o.put("uri",uri); o.put("name",name);
            o.put("title",title); o.put("titleId",titleId); o.put("contentId",contentId);
            o.put("coverUri",coverUri); return o;
        }
        static Game fromJson(JSONObject o){
            Game g=new Game(o.optString("uri"),o.optString("name","Jogo"));
            g.title=o.optString("title",g.name); g.titleId=o.optString("titleId");
            g.contentId=o.optString("contentId"); g.coverUri=o.optString("coverUri"); return g;
        }
    }

    @Override public void onCreate(Bundle state){
        super.onCreate(state); getWindow().setStatusBarColor(BG); getWindow().setNavigationBarColor(BG);
        loadLibrary(); buildUi();
    }

    private void buildUi(){
        ScrollView scroll=new ScrollView(this); scroll.setFillViewport(true); scroll.setBackgroundColor(BG);
        root=new LinearLayout(this); root.setOrientation(LinearLayout.VERTICAL);
        root.setPadding(dp(20),dp(22),dp(20),dp(30)); scroll.addView(root); libraryContent=scroll; setContentView(libraryContent);
        root.addView(text("FEX  /  ANDROID",12,ACCENT,true));
        root.addView(text("Game Space",30,TEXT,true),top(7));
        root.addView(text("Sua biblioteca de jogos em um só lugar",14,MUTED,false),top(2));

        LinearLayout hero=panel(); root.addView(hero,top(20));
        hero.addView(text("NÚCLEO NATIVO",11,MUTED,true));
        hero.addView(text("ORBIS  •  PS4",21,TEXT,true),top(6));
        orbisInfo=text(safeOrbisStatus(),12,MUTED,false); hero.addView(orbisInfo,top(7));

        LinearLayout hud=panel(); root.addView(hud,top(14));
        LinearLayout hudHeader=new LinearLayout(this); hudHeader.setOrientation(LinearLayout.HORIZONTAL);
        hudHeader.setGravity(Gravity.CENTER_VERTICAL);
        TextView hudTitle=text("HUD DE DESEMPENHO",11,MUTED,true);
        hudHeader.addView(hudTitle,new LinearLayout.LayoutParams(0,-2,1));
        Button hudToggle=smallButton("Ocultar"); hudHeader.addView(hudToggle);
        hud.addView(hudHeader);
        performanceInfo=text("Iniciando métricas…",12,TEXT,false);
        performanceInfo.setPadding(0,dp(9),0,0); hud.addView(performanceInfo);
        performanceHud=new PerformanceHud(performanceInfo);
        hudToggle.setOnClickListener(v->{
            performanceHudVisible=!performanceHudVisible;
            performanceInfo.setVisibility(performanceHudVisible?View.VISIBLE:View.GONE);
            hudToggle.setText(performanceHudVisible?"Ocultar":"Mostrar");
        });

        root.addView(text("SUA BIBLIOTECA",12,MUTED,true),top(24));
        HorizontalScrollView horizontal=new HorizontalScrollView(this);
        horizontal.setHorizontalScrollBarEnabled(false);
        gameRow=new LinearLayout(this); gameRow.setOrientation(LinearLayout.HORIZONTAL);
        horizontal.addView(gameRow); root.addView(horizontal,top(10)); refreshLibrary();

        root.addView(text("ADICIONAR JOGOS",12,MUTED,true),top(24));
        Button addPkg=button("＋   Adicionar jogo PKG"); root.addView(addPkg,top(10));
        addPkg.setOnClickListener(v->openPicker(PICK_PKG,"*/*"));
        Button addBoot=button("＋   Verificar ELF / boot.bin"); root.addView(addBoot,top(9));
        addBoot.setOnClickListener(v->openPicker(PICK_BOOT,"*/*"));
        Button checkPfs=button("＋   Verificar imagem PFS"); root.addView(checkPfs,top(9));
        checkPfs.setOnClickListener(v->openPicker(PICK_PFS,"*/*"));

        LinearLayout selected=panel(); root.addView(selected,top(16));
        selected.addView(text("ARQUIVO / DIAGNÓSTICO",11,MUTED,true));
        selectedInfo=text("Selecione um PKG ou executável para analisar.",13,TEXT,false);
        selected.addView(selectedInfo,top(7));
        root.addView(text("STATUS DO SISTEMA",12,MUTED,true),top(22));
        LinearLayout status=panel(); root.addView(status,top(9));
        runtimeInfo=text(safeDiagnostics(),12,TEXT,false); status.addView(runtimeInfo);
        Button fexInitButton=button("Inicializar contexto FEXCore (teste)");
        root.addView(fexInitButton,top(10));
        fexInitButton.setOnClickListener(v->{
            fexInitButton.setEnabled(false);
            fexInitButton.setText("Inicializando contexto...");
            new Thread(()->{
                String result;
                try{result=nativeInitializeFexContext();}
                catch(Throwable error){result="Falha ao chamar FEXCore: "+error.getMessage();}
                final String message=result;
                runOnUiThread(()->{
                    fexInitButton.setEnabled(true);
                    fexInitButton.setText("Inicializar contexto FEXCore (teste)");
                    runtimeInfo.setText(safeDiagnostics());
                    Toast.makeText(this,message,Toast.LENGTH_LONG).show();
                });
            },"fexcore-context-init").start();
        });

        Button termuxButton=button("Conectar ao Termux / Diagnóstico");
        root.addView(termuxButton,top(10));
        termuxButton.setOnClickListener(v->{
            String result=TermuxBridge.runReadOnlyDiagnostics(this);
            Toast.makeText(this,result,Toast.LENGTH_LONG).show();
        });
    }

    @Override protected void onResume(){ super.onResume(); if(performanceHud!=null) performanceHud.start(); }
    @Override protected void onPause(){ if(performanceHud!=null) performanceHud.stop(); super.onPause(); }

    private void openPicker(int request,String mime){
        Intent i=new Intent(Intent.ACTION_OPEN_DOCUMENT); i.addCategory(Intent.CATEGORY_OPENABLE);
        i.setType(request==PICK_COVER?"image/*":mime);
        i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION|Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION);
        try{startActivityForResult(i,request);}catch(Exception e){Toast.makeText(this,"Não foi possível abrir o seletor.",Toast.LENGTH_LONG).show();}
    }

    @Override protected void onActivityResult(int request,int result,Intent data){
        super.onActivityResult(request,result,data);
        if(result!=RESULT_OK||data==null||data.getData()==null)return;
        Uri uri=data.getData();
        if(request==PICK_PKG_FOLDER){try{getContentResolver().takePersistableUriPermission(uri,Intent.FLAG_GRANT_READ_URI_PERMISSION|Intent.FLAG_GRANT_WRITE_URI_PERMISSION);}catch(Exception ignored){}if(pendingPkgExportUri==null){selectedInfo.setText("Selecione primeiro um PKG.");return;}exportPkgMetadataAsync(pendingPkgExportUri,uri);pendingPkgExportUri=null;return;}
        if(request==PICK_PFS){inspectPfsAsync(uri);return;}
        try{getContentResolver().takePersistableUriPermission(uri,Intent.FLAG_GRANT_READ_URI_PERMISSION);}catch(Exception ignored){}
        if(request==PICK_COVER){
            Game g=findGame(coverTargetId);
            if(g!=null){g.coverUri=uri.toString();saveLibrary();refreshLibrary();selectedInfo.setText("Capa atualizada: "+g.title);Toast.makeText(this,"Capa adicionada.",Toast.LENGTH_SHORT).show();}
            return;
        }
        String name=queryName(uri);
        if(request==PICK_PKG){
            Game g=findGame(uri.toString());
            if(g==null){g=new Game(uri.toString(),name);games.add(g);}
            saveLibrary();refreshLibrary();selectedInfo.setText("Lendo metadados de "+name+"…");inspectPkgAsync(uri,g);
        }else if(request==PICK_BOOT){inspectBootNative(uri,name);}
    }

    private void inspectPkgAsync(Uri uri,Game game){
        new Thread(()->{
            try{
                PkgMetadataReader.Result r=PkgMetadataReader.inspect(getContentResolver(),uri);
                File detectedCover=null;
                String coverMessage="";
                try {
                    detectedCover=PkgCoverExtractor.extract(getContentResolver(),uri,getFilesDir());
                    if(detectedCover!=null) coverMessage="\nCapa automática: icon0.png encontrada.";
                } catch(Exception coverError) {
                    coverMessage="\nCapa automática indisponível: "+coverError.getMessage();
                }
                final File coverFile=detectedCover;
                final String coverNote=coverMessage;
                runOnUiThread(()->{
                    game.title=r.displayTitle(); game.titleId=r.titleId==null?"":r.titleId;
                    game.contentId=r.contentId==null?"":r.contentId;
                    if(coverFile!=null) game.coverUri=Uri.fromFile(coverFile).toString();
                    saveLibrary(); refreshLibrary();
                    selectedInfo.setText("PKG reconhecido: "+game.title
                        +(game.titleId.isEmpty()?"":"\nTitle ID: "+game.titleId)
                        +"\nContent ID: "+(game.contentId.isEmpty()?"não informado":game.contentId)
                        +"\nEntradas: "+r.entryCount+"\n"+r.note+coverNote);
                });
            }catch(Exception e){runOnUiThread(()->selectedInfo.setText("Não foi possível ler os metadados PKG: "+e.getMessage()+"\nO arquivo foi mantido na biblioteca."));}
        },"pkg-library-reader").start();
    }

    private void openFolderPicker(){Intent i=new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE);i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION|Intent.FLAG_GRANT_WRITE_URI_PERMISSION|Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION);try{startActivityForResult(i,PICK_PKG_FOLDER);}catch(Exception e){selectedInfo.setText("Não foi possível abrir o seletor de pastas.");}}
    private void exportPkgMetadataAsync(Uri pkg,Uri folder){selectedInfo.setText("Exportando metadados PKG…");new Thread(()->{String result;try{result=PkgMetadataExporter.export(getContentResolver(),pkg,folder);}catch(Exception e){result="Falha na exportação: "+e.getMessage();}final String msg=result;runOnUiThread(()->selectedInfo.setText(msg));},"pkg-export").start();}
    private void inspectPfsAsync(Uri uri){selectedInfo.setText("Validando superbloco PFS…");new Thread(()->{String result;try{result=PfsSuperblockReader.inspect(getContentResolver(),uri);}catch(Exception e){result="PFS não validado: "+e.getMessage();}final String msg=result;runOnUiThread(()->selectedInfo.setText(msg));},"pfs-check").start();}
    private void launchGame(Game game){
        showGameTestScreen(game);
    }

    private void showGameTestScreen(Game game){
        gameTestScreen=true;
        LinearLayout screen=new LinearLayout(this);
        screen.setOrientation(LinearLayout.VERTICAL);
        screen.setGravity(Gravity.CENTER_HORIZONTAL);
        screen.setPadding(dp(22),dp(28),dp(22),dp(24));
        screen.setBackgroundColor(BG);

        TextView header=text("FEX  /  GAME SPACE",12,ACCENT,true);
        screen.addView(header,top(8));
        TextView title=text(game.title,25,TEXT,true);
        title.setGravity(Gravity.CENTER);
        title.setPadding(0,dp(18),0,dp(18));
        screen.addView(title,top(16));

        ImageView cover=new ImageView(this);
        cover.setScaleType(ImageView.ScaleType.FIT_CENTER);
        if(!game.coverUri.isEmpty()){
            try{cover.setImageURI(Uri.parse(game.coverUri));}catch(Exception ignored){}
        }
        LinearLayout.LayoutParams coverLp=new LinearLayout.LayoutParams(-1,dp(230));
        screen.addView(cover,coverLp);

        TextView state=text("TELA DE TESTE ABERTA",13,Color.rgb(112,220,160),true);
        state.setGravity(Gravity.CENTER);
        screen.addView(state,top(22));

        TextView detail=text("O botão Jogar abriu a tela interna do aplicativo.\n\nEsta etapa confirma a navegação e a abertura da interface. A execução do conteúdo do PKG ainda não está ativada.",13,MUTED,false);
        detail.setGravity(Gravity.CENTER);
        detail.setPadding(dp(8),dp(12),dp(8),dp(18));
        screen.addView(detail,top(8));

        Button back=button("←  Voltar à biblioteca");
        screen.addView(back,top(18));
        back.setOnClickListener(v->returnToLibrary());
        setContentView(screen);
    }

    private void returnToLibrary(){
        if(libraryContent!=null){
            gameTestScreen=false;
            setContentView(libraryContent);
        }
    }

    @Override public void onBackPressed(){
        if(gameTestScreen){returnToLibrary();return;}
        super.onBackPressed();
    }

    private void inspectBootNative(Uri uri,String name){
        selectedInfo.setText("Classificando SELF / ELF: "+name+"…");
        new Thread(()->{
            String output;
            try{
                output=OrbisSelfInspector.inspect(getContentResolver(),uri);
                if(output.startsWith("ELF simples")){
                    try(ParcelFileDescriptor pfd=getContentResolver().openFileDescriptor(uri,"r")){
                        if(pfd==null)throw new IllegalStateException("Não foi possível abrir o arquivo.");
                        output+="\n\n"+nativeInspectOrbisFd(pfd.getFd());
                    }
                }
            }catch(Throwable e){output="Falha na pré-validação: "+e.getMessage();}
            final String result=output; runOnUiThread(()->selectedInfo.setText(name+"\n"+result));
        },"orbis-native-preflight").start();
    }

    private void refreshLibrary(){
        if(gameRow==null)return; gameRow.removeAllViews();
        if(games.isEmpty()){
            TextView empty=text("Nenhum jogo adicionado. Use “Adicionar jogo PKG” para montar sua biblioteca.",13,MUTED,false);
            empty.setPadding(dp(4),dp(14),dp(20),dp(14)); gameRow.addView(empty); return;
        }
        for(Game g:games)gameRow.addView(createGameCard(g));
    }

    private LinearLayout createGameCard(Game game){
        LinearLayout card=panel(); LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(dp(232),-2);
        lp.rightMargin=dp(12); card.setLayoutParams(lp);
        FrameLayout frame=new FrameLayout(this);
        GradientDrawable fallback=new GradientDrawable(GradientDrawable.Orientation.TL_BR,
            new int[]{Color.rgb(37,58,111),Color.rgb(87,47,113),Color.rgb(18,29,54)});
        fallback.setCornerRadius(dp(12)); frame.setBackground(fallback);
        ImageView image=new ImageView(this); image.setScaleType(ImageView.ScaleType.CENTER_CROP);
        FrameLayout.LayoutParams imageLp=new FrameLayout.LayoutParams(-1,dp(124)); frame.addView(image,imageLp);
        if(!game.coverUri.isEmpty()){
            try{image.setImageURI(Uri.parse(game.coverUri));}catch(Exception ignored){}
        }else{
            TextView generated=text(game.title+(game.titleId.isEmpty()?"":"\n"+game.titleId),15,TEXT,true);
            generated.setGravity(Gravity.CENTER); generated.setPadding(dp(12),dp(8),dp(12),dp(8));
            frame.addView(generated,imageLp);
        }
        card.addView(frame);
        TextView title=text(game.title,15,TEXT,true); title.setMaxLines(2); card.addView(title,top(10));
        card.addView(text((game.titleId.isEmpty()?"ID não identificado":game.titleId)+"  •  PKG",11,MUTED,false),top(4));
        Button cover=smallButton("Adicionar / trocar capa"); card.addView(cover,top(9));
        cover.setOnClickListener(v->{coverTargetId=game.uri;openPicker(PICK_COVER,"image/*");});
        Button play=smallButton("▶  Jogar"); card.addView(play,top(6));
        play.setOnClickListener(v->launchGame(game));
        Button inspect=smallButton("Analisar PKG"); card.addView(inspect,top(6));
        inspect.setOnClickListener(v->inspectPkgAsync(Uri.parse(game.uri),game));
        Button export=smallButton("Exportar metadados PKG"); card.addView(export,top(6));
        export.setOnClickListener(v->{pendingPkgExportUri=Uri.parse(game.uri);openFolderPicker();});
        return card;
    }

    private void loadLibrary(){
        games.clear(); String raw=getSharedPreferences("fex_library",MODE_PRIVATE).getString("games","[]");
        try{JSONArray a=new JSONArray(raw);for(int i=0;i<a.length();i++){Game g=Game.fromJson(a.getJSONObject(i));if(g.uri!=null&&!g.uri.isEmpty())games.add(g);}}catch(Exception ignored){games.clear();}
    }
    private void saveLibrary(){
        JSONArray a=new JSONArray();for(Game g:games){try{a.put(g.toJson());}catch(Exception ignored){}}
        getSharedPreferences("fex_library",MODE_PRIVATE).edit().putString("games",a.toString()).apply();
    }
    private Game findGame(String uri){for(Game g:games)if(g.uri.equals(uri))return g;return null;}
    private String queryName(Uri uri){
        try(Cursor c=getContentResolver().query(uri,null,null,null,null)){
            if(c!=null&&c.moveToFirst()){int i=c.getColumnIndex(OpenableColumns.DISPLAY_NAME);if(i>=0)return c.getString(i);}
        }catch(Exception ignored){}
        String last=uri.getLastPathSegment();return last==null?"Jogo selecionado":last;
    }
    private String safeDiagnostics(){try{return nativeGetDiagnostics();}catch(Throwable e){return "Biblioteca Android ativa; diagnóstico nativo indisponível.";}}
    private String safeOrbisStatus(){try{return nativeGetOrbisStatus();}catch(Throwable e){return "Módulo Orbis nativo indisponível.";}}
    private LinearLayout panel(){
        LinearLayout b=new LinearLayout(this);b.setOrientation(LinearLayout.VERTICAL);b.setPadding(dp(14),dp(14),dp(14),dp(14));
        GradientDrawable bg=new GradientDrawable();bg.setColor(PANEL);bg.setCornerRadius(dp(17));b.setBackground(bg);return b;
    }
    private Button button(String label){
        Button b=smallButton(label);b.setTextSize(14);b.setPadding(dp(10),dp(8),dp(10),dp(8));
        GradientDrawable bg=new GradientDrawable();bg.setColor(Color.rgb(39,54,91));bg.setCornerRadius(dp(13));b.setBackground(bg);return b;
    }
    private Button smallButton(String label){
        Button b=new Button(this);b.setText(label);b.setTextColor(TEXT);b.setTextSize(11);b.setAllCaps(false);b.setMinHeight(dp(38));b.setGravity(Gravity.CENTER);
        GradientDrawable bg=new GradientDrawable();bg.setColor(Color.rgb(32,43,68));bg.setCornerRadius(dp(10));b.setBackground(bg);return b;
    }
    private TextView text(String value,int size,int color,boolean bold){
        TextView t=new TextView(this);t.setText(value);t.setTextSize(size);t.setTextColor(color);if(bold)t.setTypeface(Typeface.DEFAULT,Typeface.BOLD);return t;
    }
    private LinearLayout.LayoutParams top(int margin){LinearLayout.LayoutParams p=new LinearLayout.LayoutParams(-1,-2);p.topMargin=dp(margin);return p;}
    private int dp(int value){return Math.round(value*getResources().getDisplayMetrics().density);}
}
