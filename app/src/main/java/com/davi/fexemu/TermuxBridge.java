package com.davi.fexemu;

import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;

public final class TermuxBridge {
    private static final String TERMUX_PACKAGE = "com.termux";
    private static final String RUN_COMMAND_PERMISSION = "com.termux.permission.RUN_COMMAND";
    private static final String ACTION_RUN_COMMAND = "com.termux.RUN_COMMAND";
    private static final String SERVICE = "com.termux.app.RunCommandService";

    private TermuxBridge() {}

    public static String runReadOnlyDiagnostics(Context context) {
        if (context.checkSelfPermission(RUN_COMMAND_PERMISSION) != PackageManager.PERMISSION_GRANTED) {
            return "Permissão RUN_COMMAND ainda não concedida ao FEX-EMU-ANDROID. Abra as informações do aplicativo e conceda a permissão adicional do Termux.";
        }

        try {
            context.getPackageManager().getPackageInfo(TERMUX_PACKAGE, 0);
            Intent intent = new Intent(ACTION_RUN_COMMAND);
            intent.setClassName(TERMUX_PACKAGE, SERVICE);
            intent.putExtra("com.termux.RUN_COMMAND_PATH",
                    "/data/data/com.termux/files/usr/bin/bash");
            intent.putExtra("com.termux.RUN_COMMAND_ARGUMENTS", new String[] {
                    "-lc",
                    "printf '\\n=== FEX-EMU-ANDROID / TERMUX ===\\n'; " +
                    "printf 'ARCH='; uname -m; " +
                    "printf 'MODEL='; getprop ro.product.model; " +
                    "printf 'ANDROID='; getprop ro.build.version.release; " +
                    "printf 'CLANG='; command -v clang || true; " +
                    "printf 'CMAKE='; command -v cmake || true; " +
                    "printf 'PROOT_DISTRO='; command -v proot-distro || true; " +
                    "printf 'DEBIAN_ROOTFS='; test -d \"$PREFIX/var/lib/proot-distro/installed-rootfs/debian\" && echo present || echo absent; " +
                    "printf 'VULKAN_LOADER='; test -r /system/lib64/libvulkan.so && echo present || echo unavailable; " +
                    "printf 'NOTE=diagnostics_only_no_game_was_started\\n'"
            });
            intent.putExtra("com.termux.RUN_COMMAND_WORKDIR",
                    "/data/data/com.termux/files/home");
            intent.putExtra("com.termux.RUN_COMMAND_BACKGROUND", false);
            intent.putExtra("com.termux.RUN_COMMAND_SESSION_ACTION", "0");
            context.startService(intent);
            return "Diagnóstico enviado ao Termux. Consulte a sessão aberta; nenhum jogo foi iniciado.";
        } catch (PackageManager.NameNotFoundException e) {
            return "Termux não está instalado com o pacote padrão com.termux.";
        } catch (SecurityException e) {
            return "Termux recusou o comando. Verifique a permissão RUN_COMMAND e allow-external-apps.";
        } catch (Exception e) {
            return "Não foi possível iniciar o Termux: " + e.getMessage();
        }
    }
}
