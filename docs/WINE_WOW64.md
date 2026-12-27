# Wine x86-64 WOW64 com Box64

## Papel de cada componente

- Box64 traduz instruções x86-64 para ARM64.
- Wine implementa a API Win32/Win64 sobre Linux.
- O modo Wine WOW64 permite executar aplicações Windows 32-bit e 64-bit usando a arquitetura WOW64, conforme a versão/build do Wine.
- PRoot fornece um rootfs ARM64 isolado em espaço de usuário; não é uma VM nem um kernel Linux completo.

## Instalação do Wine

O projeto ainda não baixa nem compila automaticamente uma build Wine WOW64. A build precisa ser compatível com Box64 e com o rootfs glibc ARM64. Builds Wine comuns para x86-64 não podem ser simplesmente instaladas com apt dentro do rootfs ARM64, pois os pacotes e dependências podem ter arquitetura incompatível.

Coloque uma build Wine WOW64 x86-64 compatível em `/opt/wine-wow64` dentro do rootfs. Ela deve conter pelo menos:

- `/opt/wine-wow64/bin/wine`
- `/opt/wine-wow64/bin/wineboot`

Configure caminhos diferentes com `FEXEMU_WINE_IN_ROOTFS` e `FEXEMU_WINEBOOT_IN_ROOTFS`, se necessário.

## Validar e criar prefixo

No Termux, com o rootfs em `$HOME/fexemu/rootfs-arm64`:

```bash
pkg install proot
export FEXEMU_ROOTFS="$HOME/fexemu/rootfs-arm64"
bash scripts/check-wine-wow64.sh
```

Para iniciar um executável Windows:

```bash
bash scripts/run-windows-x64.sh /host-home/Downloads/jogo.exe
```

O script usa um prefixo win64 em `/root/.wine-wow64`. Ajuste `FEXEMU_WINEPREFIX` para mudar o local.

## Limitações atuais

- Não existe ainda um instalador Wine automatizado neste repositório.
- O script de verificação só confirma que Wine inicia e consegue inicializar o prefixo.
- Jogos dependem de DLLs, APIs, serviços, codecs e bibliotecas específicas.
- A aceleração 3D não está pronta: a presença de Vulkan no Android não expõe automaticamente Vulkan ao Wine dentro do rootfs.
- A compatibilidade deve ser validada jogo por jogo.

Referências:
- https://github.com/ptitSeb/box64/blob/main/docs/WINE.md
- https://wiki.winehq.org/Wine
- https://wiki.winehq.org/Wine_User%27s_Guide
