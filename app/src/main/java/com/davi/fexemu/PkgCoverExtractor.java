package com.davi.fexemu;

import android.content.ContentResolver;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.channels.FileChannel;

/** Extracts only the unencrypted icon0.png metadata entry from a PS4 PKG. */
public final class PkgCoverExtractor {
    private static final long PKG_MAGIC=0x7F434E54L, ICON0_ID=0x1200L, ENCRYPTED=0x80000000L;
    private static final int HEADER_SIZE=0x1000, ENTRY_SIZE=32, MAX_ENTRIES=4096;
    private static final long MAX_ICON_BYTES=16L*1024L*1024L;
    private static final byte[] PNG={(byte)0x89,0x50,0x4e,0x47,0x0d,0x0a,0x1a,0x0a};
    private PkgCoverExtractor(){}

    public static File extract(ContentResolver resolver,Uri pkg,File filesDir)throws IOException{
        File dir=new File(filesDir,"covers");
        if(!dir.exists()&&!dir.mkdirs())throw new IOException("Não foi possível criar a pasta de capas.");
        try(ParcelFileDescriptor pfd=resolver.openFileDescriptor(pkg,"r")){
            if(pfd==null)throw new IOException("Não foi possível abrir o PKG.");
            try(FileInputStream input=new FileInputStream(pfd.getFileDescriptor());FileChannel ch=input.getChannel()){
                long size=ch.size();
                if(size<HEADER_SIZE)throw new IOException("Cabeçalho PKG incompleto.");
                ByteBuffer h=read(ch,0,HEADER_SIZE,size);
                if(u32(h,0)!=PKG_MAGIC)throw new IOException("Assinatura PKG inválida.");
                long count=u32(h,0x10),table=u32(h,0x18);
                if(count>MAX_ENTRIES)throw new IOException("Tabela PKG acima do limite.");
                range(table,count*ENTRY_SIZE,size,"tabela PKG");
                for(int i=0;i<(int)count;i++){
                    ByteBuffer e=read(ch,table+(long)i*ENTRY_SIZE,ENTRY_SIZE,size);
                    if(u32(e,0)!=ICON0_ID)continue;
                    long flags=u32(e,8),off=u32(e,16),len=u32(e,20);
                    if((flags&ENCRYPTED)!=0)throw new IOException("icon0.png está criptografado.");
                    if(len<PNG.length||len>MAX_ICON_BYTES)throw new IOException("Tamanho de icon0.png inválido.");
                    range(off,len,size,"icon0.png");
                    ByteBuffer sig=read(ch,off,PNG.length,size);
                    for(int j=0;j<PNG.length;j++)if(sig.get(j)!=PNG[j])throw new IOException("Entrada icon0 não é um PNG válido.");
                    String name="icon0_"+Integer.toHexString(pkg.toString().hashCode())+".png";
                    File target=new File(dir,name),tmp=new File(dir,name+".tmp");
                    try(FileOutputStream out=new FileOutputStream(tmp)){
                        ByteBuffer buf=ByteBuffer.allocate(64*1024);long pos=off,left=len;
                        while(left>0){buf.clear();buf.limit((int)Math.min(buf.capacity(),left));
                            int n=ch.read(buf,pos);if(n<=0)throw new IOException("Leitura incompleta de icon0.png.");
                            out.write(buf.array(),0,n);pos+=n;left-=n;}
                        out.getFD().sync();
                    }catch(IOException ex){tmp.delete();throw ex;}
                    if(target.exists()&&!target.delete()){tmp.delete();throw new IOException("Não foi possível substituir a capa.");}
                    if(!tmp.renameTo(target)){tmp.delete();throw new IOException("Não foi possível salvar a capa.");}
                    return target;
                }
                throw new IOException("Entrada icon0.png (0x1200) não encontrada no PKG.");
            }
        }
    }
    private static ByteBuffer read(FileChannel ch,long off,int len,long size)throws IOException{
        range(off,len,size,"dados");ByteBuffer b=ByteBuffer.allocate(len).order(ByteOrder.BIG_ENDIAN);long p=off;
        while(b.hasRemaining()){int n=ch.read(b,p);if(n<=0)throw new IOException("Fim inesperado do PKG.");p+=n;}b.flip();return b;
    }
    private static long u32(ByteBuffer b,int p){return Integer.toUnsignedLong(b.getInt(p));}
    private static void range(long off,long len,long size,String field)throws IOException{
        if(off<0||len<0||off>size||len>size-off)throw new IOException("Intervalo inválido em "+field+".");
    }
}
