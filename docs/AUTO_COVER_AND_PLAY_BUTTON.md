# Capas automáticas e ação Jogar

A biblioteca procura a entrada de metadados `icon0.png` (ID `0x1200`) no PKG.
Valida assinatura, tabela, flag de criptografia, assinatura PNG e limite de 16 MiB.
Se estiver legível, salva a imagem em `files/covers` no armazenamento privado do app
e guarda seu URI na biblioteca. Se estiver ausente, criptografada ou inválida, mantém
o fallback e informa o motivo. A seleção manual de capa continua disponível.

O botão **Jogar** está presente, mas informa honestamente que execução PS4 ainda não
está implementada. O projeto não possui runtime Orbis completo, backend de CPU x86-64,
bibliotecas/HLE PS4 ou tradução dos comandos gráficos da GPU. Não finge iniciar o jogo.
