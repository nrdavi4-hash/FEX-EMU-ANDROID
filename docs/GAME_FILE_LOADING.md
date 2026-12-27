# Game Space e integração Orbis nativa

## Biblioteca Android
- Biblioteca horizontal inspirada na navegação de consoles.
- Importação de PKG pelo Storage Access Framework.
- Persistência local das entradas e dos URIs autorizados.
- Leitura de TITLE, TITLE_ID e CONTENT_ID pelo leitor PKG existente.
- Capa gerada localmente com título/Title ID quando não há arte fornecida.
- Importação manual de imagem de capa por jogo; a imagem fica associada à entrada.
- Não há serviço online de busca automática de capas nesta etapa.

## Núcleo Orbis C++
O módulo native/orbis/OrbisRuntime.* é compilado dentro da biblioteca JNI fexemu.
A Activity chama o núcleo nativo para verificar um descritor de arquivo aberto pelo Android.
O verificador confirma ELF64 little-endian, x86-64, tipo ELF, tabela de program headers
e limites dos segmentos PT_LOAD.

## Limites importantes
Esta entrega integra o módulo Orbis ao C++ e faz pré-validação ELF nativa. Ela NÃO é um
loader de jogos PS4. Ainda faltam desembrulhar/validar SELF e conteúdo PKG de forma
autorizada, mapear segmentos, relocations, resolver imports, bibliotecas do sistema,
syscalls/HLE, threads, sincronização, serviços de sistema, CPU x86-64 funcional e
tradução da GPU PS4 para Vulkan Android. A execução permanece indisponível até existir
um caminho real e testado de execução.

boot.bin não é uma extensão/formato universal do PS4. O arquivo só é aceito pelo
pré-verificador se contiver um ELF64 x86-64 simples. Um SELF ou pacote não é carregado.

## Testes
A compilação Android confirma somente que o código Java/JNI/C++ compila. Testes com
ELF fixtures e, depois, homebrew de teste são necessários para validar o comportamento.
