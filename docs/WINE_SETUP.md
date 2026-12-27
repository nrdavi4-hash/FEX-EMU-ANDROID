# Wine x86-64 com Box64

Wine não é um emulador. Box64 traduz instruções x86-64 Linux; Wine implementa APIs do Windows. São camadas diferentes.

O guia upstream do Box64 recomenda Wine x86-64 WOW64 com Box64, ou Box64 + Box32 para configurações x86/x86_64. Box32 ainda é experimental. Para ARM64 Wine WOW64, o upstream aponta projetos como Hangover e exige componentes específicos.

Este repositório não baixa nem redistribui builds de terceiros do Wine. Para preparar manualmente:
1. Obtenha uma build Wine x86-64 WOW64 confiável e compatível com Box64.
2. Extraia para `/opt/wine` dentro do rootfs ARM64 (o executável esperado pelo script é `/opt/wine/bin/wine`).
3. Confirme que dependências x86-64 do Wine estão presentes no rootfs e que o Box64 consegue carregá-las.
4. Execute `scripts/run-windows-x64.sh /host-home/jogo.exe`.

A existência do executável Wine não garante inicialização de prefixo, DirectX, áudio, input ou compatibilidade com jogos. DXVK/VKD3D dependem de uma ponte gráfica funcional, que ainda não existe aqui.

Referência: https://github.com/ptitSeb/box64/blob/main/docs/WINE.md
