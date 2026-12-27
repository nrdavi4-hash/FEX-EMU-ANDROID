package com.davi.fexemu;

import android.content.ContentResolver;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import android.provider.DocumentsContract;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.channels.FileChannel;
import java.util.LinkedHashMap;
import java.util.Map;

/** Exports a conservative allowlist of plaintext PKG metadata; never decrypts PFS or SELF. */
public final class PkgMetadataExporter {
    private static final long MAGIC=0x7F434E54L, ENCRYPTED=0x80000000L;
    private static final int HEADER=0x1000, ENTRY=32, MAX_COUNT=4096;
    private static final long MAX_FILE=64L*1024*1024, MAX_TOTAL=128L*1024*1024;
    private static final Map<Long,String> ALLOW=new LinkedHashMap<>();
    static {
        ALLOW.put(0x1000L,"param.sfo"); ALLOW.put(0x1001L,"playgo-chunk.dat");
        ALLOW.put(0x1002L,"playgo-chunk.sha"); ALLOW.put(0x1003L,"playgo-manifest.xml");
        ALLOW.put(0x1004L,"pronunciation.xml"); ALLOW.put(0x1005L,"pronunciation.sig");
        ALLOW.put(0x1006L,"pic1.png"); ALLOW.put(0x1007L,"pubtoolinfo.dat");
        ALLOW.put(0x100BL,"shareparam.json"); ALLOW.put(0x100CL,"shareoverlayimage.png");
        ALLOW.put(0x100EL,"shareprivacyguardimage.png"); ALLOW.put(0x1200L,"icon0.png");
        ALLOW.put(0x1220L,"pic0.png"); ALLOW.put(0x1240L,"snd0.at9");
        ALLOW.put(0x1280L,"icon0.dds"); ALLOW.put(0x12A0L,"pic0.dds"); ALLOW.put(0x12C0L,"pic1.dds");
    }
    private PkgMetadataExporter(){}
    public static String export(ContentResolver resolver,Uri pkg,Uri folder)throws IOException {
        try(ParcelFileDescriptor pfd=resolver.openFileDescriptor(pkg,"r")) {
            if(pfd==null)throw new IOException("Não foi possível abrir o PKG.");
            try(FileInputStream in=new FileInputStream(pfd.getFileDescriptor());FileChannel ch=in.getChannel()) {
                long fileSize=ch.size(); if(fileSize<HEADER)throw new IOException("Cabeçalho PKG incompleto.");
                ByteBuffer h=read(ch,0,HEADER,fileSize);
                if(u32(h,0)!=MAGIC)throw new IOException("Assinatura PKG inválida.");
                long count=u32(h,0x10),table=u32(h,0x18),pfsOff=u64(h,0x410),pfsSize=u64(h,0x418);
                if(count>MAX_COUNT)throw new IOException("Quantidade de entradas acima do limite.");
                range(table,count*ENTRY,fileSize,"tabela de entradas");
                if(pfsSize>0)range(pfsOff,pfsSize,fileSize,"imagem PFS");
                Uri parent=DocumentsContract.buildDocumentUriUsingTree(folder,DocumentsContract.getTreeDocumentId(folder));
                long total=0;int exported=0,skipped=0;
                for(int i=0;i<(int)count;i++) {
                    ByteBuffer e=read(ch,table+(long)i*ENTRY,ENTRY,fileSize);
                    long id=u32(e,0),flags1=u32(e,8),off=u32(e,16),len=u32(e,20);
                    range(off,len,fileSize,"entrada "+i);
                    String name=ALLOW.get(id);
                    if(name==null||len==0||(flags1&ENCRYPTED)!=0){skipped++;continue;}
                    if(len>MAX_FILE||total>MAX_TOTAL-len){skipped++;continue;}
                    String mime=name.endsWith(".png")?"image/png":name.endsWith(".xml")?"application/xml":"application/octet-stream";
                    Uri target=DocumentsContract.createDocument(resolver,parent,mime,name);
                    if(target==null)throw new IOException("Não foi possível criar "+name+".");
                    try(OutputStream out=resolver.openOutputStream(target,"w")) {
                        if(out==null)throw new IOException("Não foi possível gravar "+name+".");
                        ByteBuffer buf=ByteBuffer.allocate(64*1024);long pos=off,left=len;
                        while(left>0){buf.clear();buf.limit((int)Math.min(buf.capacity(),left));int n=ch.read(buf,pos);
                            if(n<=0)throw new IOException("Leitura incompleta de "+name+".");
                            out.write(buf.array(),0,n);pos+=n;left-=n;}
                    }
                    total+=len;exported++;
                }
                return "Metadados exportados: "+exported+" arquivo(s), "+skipped+
                    " entrada(s) ignorada(s), "+total+" bytes. PFS criptografado não foi extraído.";
            }
        }
    }
    private static ByteBuffer read(FileChannel ch,long off,int len,long size)throws IOException {
        range(off,len,size,"dados");ByteBuffer b=ByteBuffer.allocate(len).order(ByteOrder.BIG_ENDIAN);long p=off;
        while(b.hasRemaining()){int n=ch.read(b,p);if(n<=0)throw new IOException("Fim inesperado do PKG.");p+=n;}b.flip();return b;
    }
    private static void range(long off,long len,long size,String what)throws IOException {
        if(off<0||len<0||off>size||len>size-off)throw new IOException("Intervalo inválido: "+what+".");
    }
    private static long u32(ByteBuffer b,int p){return Integer.toUnsignedLong(b.getInt(p));}
    private static long u64(ByteBuffer b,int p)throws IOException{long v=b.getLong(p);if(v<0)throw new IOException("Campo de 64 bits fora do limite suportado.");return v;}
}
