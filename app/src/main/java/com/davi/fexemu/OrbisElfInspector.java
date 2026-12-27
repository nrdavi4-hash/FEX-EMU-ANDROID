package com.davi.fexemu;

import android.content.ContentResolver;
import android.net.Uri;
import android.os.ParcelFileDescriptor;

import java.io.FileInputStream;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.channels.FileChannel;

/** Read-only ELF64/PS4 executable preflight. It never maps or executes segments. */
public final class OrbisElfInspector {
    private OrbisElfInspector() {}

    public static final class Result {
        public final String format;
        public final String architecture;
        public final String type;
        public final long entryPoint;
        public final int programHeaders;
        public final int loadSegments;
        public final String message;

        Result(String format, String architecture, String type, long entryPoint,
               int programHeaders, int loadSegments, String message) {
            this.format = format;
            this.architecture = architecture;
            this.type = type;
            this.entryPoint = entryPoint;
            this.programHeaders = programHeaders;
            this.loadSegments = loadSegments;
            this.message = message;
        }
    }

    public static Result inspect(ContentResolver resolver, Uri uri) throws IOException {
        try (ParcelFileDescriptor pfd = resolver.openFileDescriptor(uri, "r")) {
            if (pfd == null) throw new IOException("Não foi possível abrir o arquivo.");
            try (FileInputStream stream = new FileInputStream(pfd.getFileDescriptor());
                 FileChannel channel = stream.getChannel()) {
                long size = channel.size();
                if (size < 64) throw new IOException("Arquivo pequeno demais para um ELF64.");
                ByteBuffer h = read(channel, 0, 64, size).order(ByteOrder.LITTLE_ENDIAN);
                if (h.get(0) != 0x7f || h.get(1) != 'E' || h.get(2) != 'L' || h.get(3) != 'F') {
                    throw new IOException("Não é um ELF simples. Pode ser outro formato, um SELF ou um arquivo de dados.");
                }
                if (h.get(4) != 2) throw new IOException("ELF não é de 64 bits.");
                if (h.get(5) != 1) throw new IOException("ELF não usa little-endian.");
                int type = Short.toUnsignedInt(h.getShort(16));
                int machine = Short.toUnsignedInt(h.getShort(18));
                long entry = h.getLong(24);
                long phoff = h.getLong(32);
                int ehsize = Short.toUnsignedInt(h.getShort(52));
                int phentsize = Short.toUnsignedInt(h.getShort(54));
                int phnum = Short.toUnsignedInt(h.getShort(56));

                if (machine != 0x3E) throw new IOException("Arquitetura ELF incompatível: esperado x86-64.");
                if (ehsize < 64 || phentsize < 56 || phnum > 1024) throw new IOException("Cabeçalho ELF ou tabela de segmentos inválida.");
                if (phoff < 0 || phoff > size || (long) phentsize * phnum > size - phoff) {
                    throw new IOException("Tabela de program headers fora dos limites do arquivo.");
                }

                int loads = 0;
                for (int i = 0; i < phnum; i++) {
                    long pos = phoff + (long) i * phentsize;
                    ByteBuffer p = read(channel, pos, 56, size).order(ByteOrder.LITTLE_ENDIAN);
                    long pType = Integer.toUnsignedLong(p.getInt(0));
                    long fileOffset = p.getLong(8);
                    long virtualAddress = p.getLong(16);
                    long fileSize = p.getLong(32);
                    long memorySize = p.getLong(40);
                    if (pType == 1) {
                        if (fileOffset < 0 || fileSize < 0 || memorySize < fileSize
                                || fileOffset > size || fileSize > size - fileOffset
                                || virtualAddress < 0 || memorySize < 0
                                || virtualAddress > Long.MAX_VALUE - memorySize) {
                            throw new IOException("Segmento PT_LOAD inválido ou fora dos limites.");
                        }
                        loads++;
                    }
                }
                if (loads == 0) throw new IOException("ELF não possui segmento PT_LOAD.");
                String typeName;
                if (type == 2) typeName = "ET_EXEC";
                else if (type == 0xFE00) typeName = "ET_SCE_EXEC";
                else if (type == 0xFE10) typeName = "ET_SCE_EXEC_ASLR";
                else if (type == 0xFE18) typeName = "ET_SCE_DYNAMIC";
                else typeName = String.format("tipo ELF 0x%04X", type);
                return new Result("ELF64", "x86-64", typeName, entry, phnum, loads,
                        "Estrutura ELF validada. Isso não carrega bibliotecas Orbis, não aplica relocations e não executa o programa.");
            }
        }
    }

    private static ByteBuffer read(FileChannel channel, long offset, int length, long size) throws IOException {
        if (offset < 0 || length < 0 || offset > size || length > size - offset) {
            throw new IOException("Leitura fora dos limites do arquivo.");
        }
        ByteBuffer b = ByteBuffer.allocate(length);
        long p = offset;
        while (b.hasRemaining()) {
            int n = channel.read(b, p);
            if (n < 0) throw new IOException("Fim inesperado do arquivo.");
            if (n == 0) continue;
            p += n;
        }
        b.flip();
        return b;
    }
}
