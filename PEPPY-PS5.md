# Peppy Store para PS5

Esta prévia usa o ícone, as fontes, a paleta e as funções de desenho da Peppy. O aplicativo nativo tem o identificador experimental `PPSA98753`. A edição original de PS4 continua com o identificador `BREW00001`. Confira se o identificador da prévia já existe no seu console antes de qualquer instalação.

A edição de PS5 abre no catálogo de cinco homebrews. O catálogo de PS4 exibe seis entradas selecionadas de `apps.json` para consulta. Use o QR para conferir os requisitos de cada projeto no celular. Alguns aplicativos exigem seus próprios dados de jogo.

| Controle no PS5 | Função |
| --- | --- |
| L1 ou R1 | Alterna entre PS5 e PS4 |
| Cima ou baixo | Seleciona o item |
| X em um item de PS5 | Pede confirmação e, com outro X, baixa o ZIP |
| R2 | Amplia ou reduz o QR da versão |
| Quadrado | Marca ou desmarca um favorito |
| Triângulo | Alterna entre favoritos e catálogo |
| Círculo | Fecha o QR, cancela a confirmação ou sai dos favoritos |

O aplicativo tenta salvar um ZIP de cada vez em `/data/peppy-store-ps5`. A pasta precisa permitir gravação. O download só recebe o nome final se o tamanho e o SHA-256 coincidirem com o registro da versão. O aplicativo não extrai, instala ou executa os arquivos. Se a rede, os certificados ou a pasta impedirem o download, o QR continua disponível. Os favoritos usam `/download0` quando a gravação é permitida.

## Diferenças entre as edições

No código de PS4 desta branch, L2 abre a seção de PS5 para consulta. X amplia o QR. Círculo volta. A seção não envia ZIPs para a fila de instalação de PS4. É necessário compilar o cliente atualizado para ver essa opção. Ela não aparece no PKG de PS4 anterior.

A edição de PS5 tem catálogo local. As contas premium, FTP, atualização remota, instalação automática e o acervo completo de PS4 não fazem parte desta prévia. Não há áudio de fundo. A troca entre plataformas foi programada na Peppy, sem incluir arquivos de outra loja.

## Testes e compilação

Os testes no computador verificam a navegação e a renderização. O teste de rede usa respostas simuladas e arquivos temporários. Não há teste em PS5 físico. A compilação não certifica instalação ou compatibilidade com uma versão específica do sistema.

A automação [Peppy Store PS5](.github/workflows/peppy-ps5.yml) usa um ambiente Linux x64 e publica os artefatos na execução, sem substituir os lançamentos da loja. Veja os passos, as dependências e as revisões fixadas em [build.sh](ps5/build.sh) e [SDK_REVISION](ps5/SDK_REVISION). Para repetir os testes de transferência, execute `bash checks/verify-ps5-download.sh <pasta-do-projeto-crypto-algorithms>` depois de gerar o catálogo. A compilação do teste da seção PS5 de PS4 usa `g++ -std=c++11 -O2 native/scripts/test-five.cpp native/user_catalog.cpp -o test-five` com os recursos de interface já gerados.

As versões, páginas dos autores e somas de verificação ficam em [catalog.json](ps5/catalog.json). Rode `python3 ps5/generate.py` depois de cada alteração e inclua o cabeçalho atualizado de PS4 no mesmo commit. Os créditos estão em [CREDITS.txt](ps5/CREDITS.txt).
