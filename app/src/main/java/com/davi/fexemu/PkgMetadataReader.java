package com.davi.fexemu;

import android.content.ContentResolver;
import android.net.Uri;
import android.os.ParcelFileDescriptor;

import java.io.FileInputStream;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.channels.FileChannel;
import java.nio.charset.StandardCharsets;
import java.util.LinkedHashMap;
import java.util.Map;

/**
 * Read-only PS4 PKG metadata inspector.
 * It does not decrypt the PFS image, install content, or execute code.
 */
public final class PkgMetadataReader {
    private static final long PKG_MAGIC = 0x7F434E54L; // "\u007fCNT"
    private static final int HEADER_SIZE = 0x1000;
    private static final int ENTRY_SIZE = 32;
    private static final int MAX_ENTRIES = 4096;
    private static final int MAX_SFO_SIZE = 4 * 1024 * 1024;

    private PkgMetadataReader() {}

    public static final class Result {
        public final String contentId;
        public final String titleId;
        public final long packageSize;
        public final long bodyOffset;
        public final long bodySize;
        public final int entryCount;
        public final Map<String, String> sfo;
        public final String note;

        Result(String contentId, String titleId, long packageSize, long bodyOffset,
               long bodySize, int entryCount, Map<String, String> sfo, String note) {
            this.contentId = contentId;
            this.titleId = titleId;
            this.packageSize = packageSize;
            this.bodyOffset = bodyOffset;
            this.bodySize = bodySize;
            this.entryCount = entryCount;
            this.sfo = sfo;
            this.note = note;
        }

        public String displayTitle() {
            String title = sfo.get("TITLE");
            return title == null || title.trim().isEmpty() ? "Título não disponível" : title;
        }
    }

    public static Result inspect(ContentResolver resolver, Uri uri) throws IOException {
        try (ParcelFileDescriptor pfd = resolver.openFileDescriptor(uri, "r")) {
            if (pfd == null) throw new IOException("Não foi possível abrir o arquivo.");
            try (FileInputStream stream = new FileInputStream(pfd.getFileDescriptor());
                 FileChannel channel = stream.getChannel()) {
                long fileSize = channel.size();
                if (fileSize < HEADER_SIZE) throw new IOException("Arquivo menor que o cabeçalho PKG.");

                ByteBuffer header = read(channel, 0, HEADER_SIZE, fileSize);
                long magic = u32(header, 0);
                if (magic != PKG_MAGIC) throw new IOException("Assinatura inválida: não parece ser um PKG de PS4.");

                long fileCount = u32(header, 0x0C);
                long entryCountLong = u32(header, 0x10);
                long tableOffset = u32(header, 0x18);
                long bodyOffset = u64(header, 0x20);
                long bodySize = u64(header, 0x28);
                String contentId = ascii(header, 0x40, 0x24);
                String titleId = findTitleId(contentId);

                if (entryCountLong > MAX_ENTRIES) throw new IOException("Tabela PKG excede o limite de segurança.");
                int entryCount = (int) entryCountLong;
                long tableBytes = (long) entryCount * ENTRY_SIZE;
                checkRange(tableOffset, tableBytes, fileSize, "tabela de entradas");
                if (bodySize > 0) checkRange(bodyOffset, bodySize, fileSize, "corpo do pacote");

                Map<String, String> sfo = new LinkedHashMap<>();
                for (int i = 0; i < entryCount; i++) {
                    long pos = tableOffset + (long) i * ENTRY_SIZE;
                    ByteBuffer entry = read(channel, pos, ENTRY_SIZE, fileSize);
                    long id = u32(entry, 0);
                    long dataOffset = u32(entry, 16);
                    long dataSize = u32(entry, 20);
                    if (id == 0x1000L && dataSize > 0 && dataSize <= MAX_SFO_SIZE) {
                        checkRange(dataOffset, dataSize, fileSize, "param.sfo");
                        ByteBuffer sfoBytes = read(channel, dataOffset, (int) dataSize, fileSize);
                        sfo.putAll(parseSfo(sfoBytes));
                        break;
                    }
                }

                String note = sfo.isEmpty()
                        ? "Cabeçalho e tabela lidos. param.sfo não foi encontrado em formato legível; entradas criptografadas não são descriptografadas."
                        : "Metadados param.sfo lidos. O conteúdo PFS principal permanece criptografado e não foi extraído.";
                return new Result(contentId, titleId, fileSize, bodyOffset, bodySize,
                        entryCount, sfo, "Arquivos declarados no cabeçalho: " + fileCount + ". " + note);
            }
        }
    }

    private static Map<String, String> parseSfo(ByteBuffer data) throws IOException {
        Map<String, String> values = new LinkedHashMap<>();
        if (data.remaining() < 20 || data.get(0) != 0 || data.get(1) != 'P'
                || data.get(2) != 'S' || data.get(3) != 'F') {
            throw new IOException("param.sfo possui assinatura ou tamanho inválido.");
        }
        data.order(ByteOrder.LITTLE_ENDIAN);
        long keyOffset = u32le(data, 8);
        long valueOffset = u32le(data, 12);
        long count = u32le(data, 16);
        if (count > 4096 || 20L + count * 16L > data.limit()) {
            throw new IOException("Tabela param.sfo inválida.");
        }
        for (int i = 0; i < (int) count; i++) {
            int p = 20 + i * 16;
            int keyRel = u16le(data, p);
            int format = u16le(data, p + 2);
            long length = u32le(data, p + 4);
            long valueRel = u32le(data, p + 12);
            long keyPos = keyOffset + keyRel;
            long valuePos = valueOffset + valueRel;
            if (keyPos < 0 || keyPos >= data.limit() || valuePos < 0
                    || length > data.limit() || valuePos + length > data.limit()) continue;
            String key = readCString(data, (int) keyPos, (int) (data.limit() - keyPos));
            if (key.isEmpty() || length == 0) continue;
            if (format == 0x0204 || format == 0x0004) {
                int n = (int) length;
                while (n > 0 && data.get((int) valuePos + n - 1) == 0) n--;
                if (n > 0) {
                    byte[] bytes = new byte[n];
                    ByteBuffer copy = data.duplicate();
                    copy.position((int) valuePos);
                    copy.get(bytes);
                    values.put(key, new String(bytes, StandardCharsets.UTF_8));
                }
            } else if (format == 0x0404 && length >= 4) {
                values.put(key, Integer.toString(data.getInt((int) valuePos)));
            }
        }
        return values;
    }

    private static ByteBuffer read(FileChannel channel, long offset, int length, long fileSize) throws IOException {
        checkRange(offset, length, fileSize, "dados");
        ByteBuffer buffer = ByteBuffer.allocate(length).order(ByteOrder.BIG_ENDIAN);
        long position = offset;
        while (buffer.hasRemaining()) {
            int n = channel.read(buffer, position);
            if (n < 0) throw new IOException("Fim inesperado do arquivo.");
            if (n == 0) continue;
            position += n;
        }
        buffer.flip();
        return buffer;
    }

    private static void checkRange(long offset, long length, long fileSize, String what) throws IOException {
        if (offset < 0 || length < 0 || offset > fileSize || length > fileSize - offset) {
            throw new IOException("Intervalo inválido em " + what + ".");
        }
    }

    private static long u32(ByteBuffer b, int p) { return Integer.toUnsignedLong(b.getInt(p)); }
    private static long u64(ByteBuffer b, int p) {
        long value = b.getLong(p);
        if (value < 0) throw new IllegalArgumentException("Campo de 64 bits excede o limite suportado.");
        return value;
    }
    private static long u32le(ByteBuffer b, int p) { return Integer.toUnsignedLong(b.getInt(p)); }
    private static int u16le(ByteBuffer b, int p) { return Short.toUnsignedInt(b.getShort(p)); }

    private static String ascii(ByteBuffer b, int offset, int length) {
        byte[] bytes = new byte[length];
        ByteBuffer copy = b.duplicate();
        copy.position(offset);
        copy.get(bytes);
        int end = 0;
        while (end < bytes.length && bytes[end] != 0) end++;
        return new String(bytes, 0, end, StandardCharsets.US_ASCII).trim();
    }

    private static String readCString(ByteBuffer b, int offset, int max) {
        int end = 0;
        while (end < max && b.get(offset + end) != 0) end++;
        byte[] bytes = new byte[end];
        ByteBuffer copy = b.duplicate();
        copy.position(offset);
        copy.get(bytes);
        return new String(bytes, StandardCharsets.UTF_8);
    }

    private static String findTitleId(String contentId) {
        if (contentId == null) return "";
        int dash = contentId.indexOf('-');
        if (dash < 0 || dash + 10 > contentId.length()) return "";
        String candidate = contentId.substring(dash + 1, dash + 10);
        return candidate.matches("[A-Z]{4}[0-9]{5}") ? candidate : "";
    }
}
