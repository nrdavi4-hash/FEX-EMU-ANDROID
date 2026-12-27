package com.davi.fexemu;

import android.content.ContentResolver;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import java.io.FileInputStream;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.channels.FileChannel;

/** Read-only classifier for SELF-like containers and plain ELF. Does not unwrap or decrypt. */
public final class OrbisSelfInspector {
    private OrbisSelfInspector(){}
    public static String inspect(ContentResolver resolver, Uri uri)throws IOException {
        try(ParcelFileDescriptor pfd=resolver.openFileDescriptor(uri,"r")){
            if(pfd==null)throw new IOException("Não foi possível abrir o arquivo.");
            try(FileInputStream in=new FileInputStream(pfd.getFileDescriptor());FileChannel ch=in.getChannel()){
                if(ch.size()<4)throw new IOException("Arquivo pequeno demais.");
                ByteBuffer b=ByteBuffer.allocate((int)Math.min(64,ch.size()));
                long pos=0;while(b.hasRemaining()){int n=ch.read(b,pos);if(n<=0)throw new IOException("Leitura incompleta.");pos+=n;}
                b.flip();
                int a=b.get(0)&255,c=b.get(1)&255,d=b.get(2)&255,e=b.get(3)&255;
                if(a==0x7f&&c=='E'&&d=='L'&&e=='F')return "ELF simples detectado. Encaminhe para a pré-validação ELF64; detecção não significa execução.";
                if(a=='S'&&c=='E'&&d=='C'&&e==0)return "Contêiner Sony SCE/SELF provável detectado. O cabeçalho protegido não foi aberto; descriptografia, validação criptográfica e execução não são suportadas.";
                if(a=='S'&&c=='E'&&d=='L'&&e=='F')return "Marcador SELF detectado. Conteúdo protegido não será descriptografado nem executado.";
                return "Formato não identificado como ELF simples ou contêiner SELF conhecido.";
            }
        }
    }
}
