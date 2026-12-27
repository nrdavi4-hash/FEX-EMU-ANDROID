# Box64: compilação e estado do runtime

## O que este projeto faz agora

O aplicativo Android carrega uma biblioteca JNI própria. Essa biblioteca consulta o loader Vulkan e verifica caminhos de configuração informados pelo ambiente. **Ela ainda não inicia Box64 nem executa ELF x86-64.**

Box64 não deve ser simplesmente adicionado como mais um arquivo-fonte ao alvo JNI: o projeto upstream é um runtime Linux, com dependências e integração de sistema próprias. O APK Android usa Bionic; um rootfs Linux ARM64 normalmente usa glibc. A fronteira entre esses ambientes precisa ser tratada explicitamente.

## Compilar o Box64

1. Sincronize os submódulos: `bash scripts/init-submodules.sh`.
2. Entre em uma distro Linux ARM64 com glibc (por exemplo, uma distro ARM64 executada via PRoot).
3. Garanta que `cmake`, `ninja`, compilador C/C++ e dependências do Box64 estejam instalados.
4. Execute `bash scripts/build-box64.sh`.

O script configura `ARM64=ON`, `ARM_DYNAREC=ON` e `BAD_SIGNAL=ON`. Ele recusa execução em host que não seja ARM64. **Não compile Box64 no Termux nativo esperando executar programas Linux: a documentação upstream classifica esse modo como experimental e diz que ele não executa binários Linux.**

## Configuração reconhecida pela camada JNI

A camada de diagnóstico reconhece duas variáveis de ambiente:
- `FEXEMU_BOX64`: caminho absoluto para um executável Box64 com permissão de execução.
- `FEXEMU_ROOTFS`: caminho para um diretório rootfs Linux ARM64.

A presença desses dois caminhos só muda o diagnóstico para "arquivos encontrados". Não significa que o ambiente esteja inicializado nem que o lançamento de processos esteja implementado.

## Próximas etapas obrigatórias

1. Empacotar/instalar Box64 e suas bibliotecas auxiliares dentro de um rootfs ARM64 compatível.
2. Integrar um launcher Linux/PRoot real e validar as limitações de sandbox, permissões, sinais e chamadas de sistema no Android.
3. Executar primeiro um programa Linux x86-64 mínimo e registrar stdout, stderr e código de saída.
4. Implementar gestão de processos, diretórios, variáveis de ambiente e montagem de caminhos.
5. Só depois integrar Wine/Proton para executáveis Windows.
6. Implementar e testar a ponte gráfica separadamente. O driver Vulkan Mali do Android não torna automaticamente disponíveis as bibliotecas gráficas Linux convidadas.

## Referências upstream

- [Box64](https://github.com/ptitSeb/box64)
- [Box64 - compilação](https://github.com/ptitSeb/box64/blob/main/docs/COMPILE.md)
- [Box64 - Wine](https://github.com/ptitSeb/box64/blob/main/docs/WINE.md)
- [FEX](https://github.com/FEX-Emu/FEX)
- [Android NDK - CMake](https://developer.android.com/ndk/guides/cmake)
