package com.davi.fexemu;

import android.app.Activity;
import android.content.Intent;
import android.database.Cursor;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.net.Uri;
import android.os.Bundle;
import android.provider.OpenableColumns;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

import java.util.Locale;

public final class MainActivity extends Activity {
    private static final int PICK_GAME = 4101;
    private static final int PICK_BOOT = 4102;
    private static final int BG = Color.rgb(10, 13, 22);
    private static final int PANEL = Color.rgb(21, 27, 42);
    private static final int TEXT = Color.rgb(239, 243, 255);
    private static final int MUTED = Color.rgb(151, 163, 187);
    private static final int ACCENT = Color.rgb(100, 126, 255);

    private LinearLayout root;
    private LinearLayout library;
    private TextView selectedInfo;
    private TextView runtimeInfo;
    private Uri selectedUri;
    private String selectedName = "Nenhum arquivo selecionado";

    static {
        try { System.loadLibrary("fexemu"); } catch (Throwable ignored) { }
    }

    private static native String nativeGetDiagnostics();

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        getWindow().setStatusBarColor(BG);
        getWindow().setNavigationBarColor(BG);
        getWindow().getDecorView().setSystemUiVisibility(0);
        buildUi();
    }

    private void buildUi() {
        ScrollView scroll = new ScrollView(this);
        scroll.setFillViewport(true);
        scroll.setBackgroundColor(BG);
        root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setPadding(dp(20), dp(22), dp(20), dp(28));
        scroll.addView(root);
        setContentView(scroll);

        TextView brand = text("FEX  /  ANDROID", 13, ACCENT, true);
        root.addView(brand);
        TextView title = text("Sua biblioteca", 29, TEXT, true);
        LinearLayout.LayoutParams titleLp = params(-1, -2);
        titleLp.topMargin = dp(8);
        root.addView(title, titleLp);
        TextView subtitle = text("Central de jogos e arquivos do sistema", 14, MUTED, false);
        root.addView(subtitle, params(-1, -2));

        LinearLayout hero = panel();
        LinearLayout.LayoutParams heroLp = params(-1, -2);
        heroLp.topMargin = dp(22);
        root.addView(hero, heroLp);
        hero.addView(text("NÚCLEO DE EXECUÇÃO", 11, MUTED, true));
        TextView core = text("Orbis / PS4: não integrado", 18, TEXT, true);
        LinearLayout.LayoutParams coreLp = params(-1, -2);
        coreLp.topMargin = dp(9);
        hero.addView(core, coreLp);
        TextView coreDesc = text("Esta versão oferece a biblioteca e a seleção de arquivos. Ainda não executa jogos PS4: falta implementar o loader Orbis, HLE, CPU e tradução gráfica.", 13, MUTED, false);
        LinearLayout.LayoutParams descLp = params(-1, -2);
        descLp.topMargin = dp(7);
        hero.addView(coreDesc, descLp);

        TextView section = text("ADICIONAR CONTEÚDO", 12, MUTED, true);
        LinearLayout.LayoutParams sectionLp = params(-1, -2);
        sectionLp.topMargin = dp(24);
        root.addView(section, sectionLp);

        Button addPkg = button("＋   Selecionar jogo .PKG");
        root.addView(addPkg, top(12));
        addPkg.setOnClickListener(v -> openPicker(PICK_GAME));

        Button addBoot = button("＋   Selecionar boot.bin");
        root.addView(addBoot, top(10));
        addBoot.setOnClickListener(v -> openPicker(PICK_BOOT));

        LinearLayout chosen = panel();
        root.addView(chosen, top(18));
        chosen.addView(text("ARQUIVO SELECIONADO", 11, MUTED, true));
        selectedInfo = text(selectedName, 15, TEXT, true);
        chosen.addView(selectedInfo, top(8));
        TextView hint = text("A seleção mantém acesso ao arquivo pelo Android Storage Access Framework. Nenhum conteúdo é instalado ou executado nesta etapa.", 12, MUTED, false);
        chosen.addView(hint, top(7));

        TextView libraryTitle = text("BIBLIOTECA", 12, MUTED, true);
        root.addView(libraryTitle, top(24));
        library = new LinearLayout(this);
        library.setOrientation(LinearLayout.VERTICAL);
        root.addView(library, top(10));
        TextView empty = text("Sua biblioteca está vazia. Selecione um arquivo acima para identificá-lo.", 13, MUTED, false);
        library.addView(empty);

        TextView statusTitle = text("DIAGNÓSTICO", 12, MUTED, true);
        root.addView(statusTitle, top(24));
        LinearLayout status = panel();
        root.addView(status, top(10));
        runtimeInfo = text("Box64: " + safeRuntime() + "\nPS4 / Orbis: não disponível\nCarregador PKG: somente seleção de arquivo\nboot.bin: formato ainda não definido", 13, TEXT, false);
        status.addView(runtimeInfo);
    }

    private void openPicker(int request) {
        Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
        intent.addCategory(Intent.CATEGORY_OPENABLE);
        intent.setType("*/*");
        intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION);
        try { startActivityForResult(intent, request); }
        catch (Exception e) { Toast.makeText(this, "Não foi possível abrir o seletor de arquivos.", Toast.LENGTH_LONG).show(); }
    }

    @Override protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);
        if (resultCode != RESULT_OK || data == null || data.getData() == null) return;
        Uri uri = data.getData();
        try {
            getContentResolver().takePersistableUriPermission(uri, Intent.FLAG_GRANT_READ_URI_PERMISSION);
        } catch (Exception ignored) { }
        String name = queryName(uri);
        String lower = name.toLowerCase(Locale.ROOT);
        long size = querySize(uri);
        String type;
        String detail;
        if (lower.endsWith(".pkg")) {
            type = "Pacote PKG";
            detail = "Arquivo identificado. A leitura da estrutura interna, instalação e execução Orbis ainda não foram implementadas.";
        } else if (lower.endsWith("boot.bin")) {
            type = "boot.bin";
            detail = "Arquivo identificado pelo nome. Não existe ainda um formato de boot.bin definido neste projeto; não será executado.";
        } else {
            type = "Arquivo não reconhecido";
            detail = "Esperado um arquivo .pkg ou boot.bin.";
        }
        selectedUri = uri;
        selectedName = name;
        selectedInfo.setText(name + "\n" + type + " • " + formatSize(size));
        library.removeAllViews();
        LinearLayout card = panel();
        library.addView(card);
        card.addView(text(name, 15, TEXT, true));
        card.addView(text(type + " • " + formatSize(size), 12, ACCENT, true), top(6));
        card.addView(text(detail, 12, MUTED, false), top(7));
        if (lower.endsWith(".pkg")) inspectPkgAsync(uri, card);
        else if (lower.endsWith(".bin")) inspectBootAsync(uri, card);
        Toast.makeText(this, "Arquivo selecionado: " + name, Toast.LENGTH_SHORT).show();
    }

    private void inspectBootAsync(Uri uri, LinearLayout card) {
        TextView progress = text("Verificando estrutura ELF…", 12, ACCENT, false);
        card.addView(progress, top(8));
        Thread worker = new Thread(() -> {
            try {
                OrbisElfInspector.Result result = OrbisElfInspector.inspect(getContentResolver(), uri);
                runOnUiThread(() -> progress.setText(result.format + " • " + result.architecture
                        + "\\nTipo: " + result.type
                        + "\\nEntry point: 0x" + Long.toHexString(result.entryPoint)
                        + "\\nProgram headers: " + result.programHeaders
                        + " • Segmentos carregáveis: " + result.loadSegments
                        + "\\n" + result.message));
            } catch (Exception e) {
                runOnUiThread(() -> progress.setText("Arquivo não validado como ELF PS4: " + e.getMessage()
                        + "\\nboot.bin ainda não possui um formato de inicialização definido neste projeto."));
            }
        }, "orbis-elf-inspector");
        worker.start();
    }

    private void inspectPkgAsync(Uri uri, LinearLayout card) {
        TextView progress = text("Analisando cabeçalho e metadados PKG…", 12, ACCENT, false);
        card.addView(progress, top(8));
        Thread worker = new Thread(() -> {
            try {
                PkgMetadataReader.Result result = PkgMetadataReader.inspect(getContentResolver(), uri);
                runOnUiThread(() -> {
                    progress.setText("PKG válido • " + result.displayTitle()
                            + (result.titleId.isEmpty() ? "" : "\\nTitle ID: " + result.titleId)
                            + "\\nContent ID: " + (result.contentId.isEmpty() ? "não informado" : result.contentId)
                            + "\\nEntradas: " + result.entryCount
                            + "\\n" + result.note);
                    selectedInfo.setText(selectedName + "\\nPKG analisado • " + formatSize(result.packageSize));
                });
            } catch (Exception e) {
                runOnUiThread(() -> progress.setText("Falha na análise: " + e.getMessage()));
            }
        }, "pkg-metadata-reader");
        worker.start();
    }

    private String queryName(Uri uri) {
        try (Cursor c = getContentResolver().query(uri, null, null, null, null)) {
            if (c != null && c.moveToFirst()) {
                int i = c.getColumnIndex(OpenableColumns.DISPLAY_NAME);
                if (i >= 0) return c.getString(i);
            }
        } catch (Exception ignored) { }
        String last = uri.getLastPathSegment();
        return last == null ? "arquivo selecionado" : last;
    }

    private long querySize(Uri uri) {
        try (Cursor c = getContentResolver().query(uri, new String[]{OpenableColumns.SIZE}, null, null, null)) {
            if (c != null && c.moveToFirst()) {
                int i = c.getColumnIndex(OpenableColumns.SIZE);
                if (i >= 0 && !c.isNull(i)) return c.getLong(i);
            }
        } catch (Exception ignored) { }
        return -1;
    }

    private String safeRuntime() {
        try { return nativeGetDiagnostics(); }
        catch (Throwable e) { return "diagnóstico nativo indisponível"; }
    }

    private String formatSize(long bytes) {
        if (bytes < 0) return "tamanho indisponível";
        if (bytes < 1024) return bytes + " B";
        if (bytes < 1024 * 1024) return String.format(Locale.ROOT, "%.1f KB", bytes / 1024.0);
        if (bytes < 1024L * 1024L * 1024L) return String.format(Locale.ROOT, "%.1f MB", bytes / (1024.0 * 1024.0));
        return String.format(Locale.ROOT, "%.2f GB", bytes / (1024.0 * 1024.0 * 1024.0));
    }

    private LinearLayout panel() {
        LinearLayout box = new LinearLayout(this);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setPadding(dp(16), dp(15), dp(16), dp(15));
        GradientDrawable bg = new GradientDrawable();
        bg.setColor(PANEL);
        bg.setCornerRadius(dp(18));
        box.setBackground(bg);
        return box;
    }

    private Button button(String label) {
        Button b = new Button(this);
        b.setText(label);
        b.setTextColor(TEXT);
        b.setTextSize(14);
        b.setAllCaps(false);
        b.setGravity(Gravity.CENTER);
        GradientDrawable bg = new GradientDrawable();
        bg.setColor(Color.rgb(37, 48, 78));
        bg.setCornerRadius(dp(14));
        b.setBackground(bg);
        return b;
    }

    private TextView text(String value, int size, int color, boolean bold) {
        TextView t = new TextView(this);
        t.setText(value);
        t.setTextSize(size);
        t.setTextColor(color);
        if (bold) t.setTypeface(Typeface.DEFAULT, Typeface.BOLD);
        return t;
    }

    private LinearLayout.LayoutParams params(int w, int h) {
        return new LinearLayout.LayoutParams(w, h);
    }

    private LinearLayout.LayoutParams top(int margin) {
        LinearLayout.LayoutParams p = params(-1, -2);
        p.topMargin = dp(margin);
        return p;
    }

    private int dp(int value) {
        return Math.round(value * getResources().getDisplayMetrics().density);
    }
}
