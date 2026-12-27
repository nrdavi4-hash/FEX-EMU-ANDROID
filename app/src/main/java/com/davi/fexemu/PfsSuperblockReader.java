package com.davi.fexemu;

import android.content.ContentResolver;
import android.net.Uri;
import android.os.ParcelFileDescriptor;
import java.io.FileInputStream;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.channels.FileChannel;

/** Read-only superblock check for an already-decoded PFS image. */
public final class PfsSuperblockReader {
    private static final long FORMAT=20130315L;
    private PfsSuperblockReader(){}
    public static String inspect(ContentResolver resolver,Uri uri)throws IOException {
        try(ParcelFileDescriptor pfd=resolver.openFileDescriptor(uri,"r")) {
            if(pfd==null)throw new IOException("Não foi possível abrir a imagem.");
            try(FileInputStream in=new FileInputStream(pfd.getFileDescriptor());FileChannel ch=in.getChannel()) {
                if(ch.size()<0x60)throw new IOException("Arquivo pequeno demais para um superbloco PFS.");
                ByteBuffer b=ByteBuffer.allocate(0x60).order(ByteOrder.LITTLE_ENDIAN);long pos=0;
                while(b.hasRemaining()){int n=ch.read(b,pos);if(n<=0)throw new IOException("Leitura incompleta.");pos+=n;}
                b.flip();long version=b.getLong(0),format=b.getLong(8);
                int mode=Short.toUnsignedInt(b.getShort(0x1C));
                long block=Integer.toUnsignedLong(b.getInt(0x20)),inodes=b.getLong(0x30);
                long data=b.getLong(0x38),inodeBlocks=b.getLong(0x40);
                if(version!=1)throw new IOException("Versão PFS não reconhecida: "+version+".");
                if(format!=FORMAT)throw new IOException("Formato PFS inválido: "+format+".");
                if(block<4096||block>32L*1024*1024||(block&(block-1))!=0)throw new IOException("Tamanho de bloco inválido.");
                if(inodes<0||data<0||inodeBlocks<0)throw new IOException("Contadores PFS inválidos.");
                return "Superbloco PFS reconhecido. Versão "+version+", bloco "+block+
                    " bytes, inodes "+inodes+", blocos de dados "+data+", blocos de inode "+inodeBlocks+
                    ", modo criptografado "+(((mode&4)!=0)?"sim":"não")+
                    ". Verificação estrutural; não montou nem extraiu o sistema de arquivos.";
            }
        }
    }
}
