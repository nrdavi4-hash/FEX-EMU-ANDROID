# Etapa 1 — PKG e PFS

## Entregue nesta etapa

- Validação do cabeçalho PKG, da tabela de entradas e dos intervalos dentro do arquivo.
- Leitura dos campos ID, flags, offset e tamanho de cada entrada.
- Identificação de entradas criptografadas pelo bit 31 de flags1.
- Exportação por Android Storage Access Framework de uma allowlist de metadados conhecidos, somente quando não criptografados.
- Limites de 64 MiB por arquivo e 128 MiB por exportação.
- Verificador somente leitura do superbloco PFS para uma imagem já decodificada.

## Limitações

O PFS principal de PKGs PS4 é criptografado e assinado. Esta etapa não descriptografa o PFS, não monta o filesystem, não instala jogos e não executa código. Entradas criptografadas, licenças e chaves são ignoradas. Para validar o superbloco, selecione uma imagem PFS que já esteja decodificada por meios autorizados.

A compilação Android verifica o APK, não a compatibilidade com jogos nem com a GPU Mali.


Build automation: este documento acompanha a validação do workflow Android do repositório.
