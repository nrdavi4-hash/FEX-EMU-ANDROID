# Box64 e execução de ELF x86-64

## Estado honesto da implementação

O repositório contém scripts de preparação e launchers experimentais. O APK Android ainda não inicia processos Box64 diretamente; os launchers são executados no shell do Termux, com PRoot e um rootfs ARM64/glibc. Isso é uma etapa de validação, não uma integração final na interface do aplicativo.

## Preparação

1. Sincronize o submódulo Box64: `bash scripts/init-submodules.sh`.
2. Prepare um rootfs Debian ARM64/glibc usando `scripts/prepare-rootfs.sh` em um host Linux ARM64 com debootstrap e privilégios administrativos.
3. Compile Box64 dentro do rootfs com `scripts/build-box64-in-rootfs.sh`.
4. No Android/Termux, instale PRoot e configure `FEXEMU_ROOTFS` para o caminho absoluto do rootfs extraído e acessível.
5. Coloque um ELF Linux x86-64 no rootfs ou na pasta do host compartilhada em `/host-home`.
6. Execute `bash scripts/run-linux-x64.sh /caminho/absoluto/do/programa`.

O launcher verifica a presença de PRoot, rootfs e Box64. O sucesso dessas verificações não garante compatibilidade do programa: bibliotecas, syscalls, sinais e recursos do Android podem impedir a execução.

## Limites

- Box64 executa programas Linux x86-64 em Linux ARM64; não é um emulador Windows.
- O rootfs convidado usa glibc, enquanto o Android usa Bionic. O launcher PRoot mantém a execução no ambiente convidado, mas não elimina todas as incompatibilidades.
- Não use binários Box64 compilados para Android/Bionic como se fossem automaticamente binários Linux/glibc, nem o inverso.
- Jogos 32-bit e componentes 32-bit podem exigir suporte adicional; este runtime é voltado primeiro a ELF x86-64.
- A ponte gráfica para Vulkan/Wayland/X11 ainda não está implementada.

## Referências

- https://github.com/ptitSeb/box64
- https://github.com/ptitSeb/box64/blob/main/docs/COMPILE.md
- https://github.com/termux/proot
