// Catalogo de apresentacao. Incluir depois de Item/SEC/ROT/OPC/MAIS.
// A ordem do enum, CHAVE e valor[] nao participa deste mapa: reordenar aqui nao
// mexe em nada que esta no disco ou na conta.
//
// 2.0.3 (estudo ajustes-ux, aprovado pelo dono em 07/10): as categorias seguem
// com os NOMES que a comunidade conhece, mas na ordem da tarefa — Assistir
// (Reproducao, Idiomas e legendas, Fontes e addons), Telas (Tela
// inicial, Aparencia, Pagina do titulo, Cartazes e trailers) e Conta e sistema
// (Conta e servicos, Esta TV, Sobre e ajuda). O que e tecnico fica DEPOIS do
// MAIS() da categoria: uma linha "Mais opcoes · N" fechada no fim da lista, que
// o OK abre no lugar (sem terceira tela). A pilula "Avancadas" do indice abre
// todas de uma vez. uxAvancada() le esta tabela; nao ha outra lista.
//
// 2.1 (Nuvio_GO, dono): 11 categorias — Destaque, Fileiras da Home, Galeria,
// Addons e fontes, Cartazes e conteudo, Pagina do titulo, Aparencia, Barra lateral,
// Idiomas e legendas, Reproducao, Conta e sobre. O que o dono fixou fica FORA da tela:
// FIXAS[] em ajustes.c (valor interno) e SO_FORA[] (botoes que perderam o sentido).
static const Item TELA[] = {
  // Os quatro guias: uma entrada cada, o OK abre o guia na hora (ajAbrirGuia). Cada um e uma "categoria" de
  // uma linha so, para morar na primeira coluna do painel.
  SEC("Guia de layout", "Início, Galeria, menu e aparência", "aj_layout-list"),
    OPC(AJ_LG_TUDO),
    // As opcoes que o guia de layout edita (lgMovida as tira da lista); ficam aqui so para constar em TELA, uma vez.
    ROT("Vidro"),
      OPC(AJ_VIDRO), OPC(AJ_VIDRO_CONTORNO), OPC(AJ_VIDRO_OPAC), OPC(AJ_VIDRO_FOSCO), OPC(AJ_VIDRO_QUALIDADE),
    ROT("Texto e tamanho"),
      OPC(AJ_FONTE_UI),
    ROT("Limpar biblioteca"),
      OPC(AJ_BIB_ESPACO), OPC(AJ_PREVIA_TITULO),
  SEC("Guia de tamanhos", "Tamanho de cada parte da tela", "aj_layout-dashboard"),
    OPC(AJ_TAMANHOS),
  SEC("Guia de desempenho", "Resolução, efeitos e memória", "aj_gauge"),
    OPC(AJ_DESEMPENHO_GUIA),
    // Idem: as opcoes e o teste do aparelho moram no guia de desempenho.
    ROT("Imagem e desempenho"),
      OPC(AJ_RESOLUCAO), OPC(AJ_GPU_EFEITOS), OPC(AJ_AMPLIACAO_ALGO), OPC(AJ_AMPLIACAO_NITIDEZ),
      OPC(AJ_QUALIDADE_IMG), OPC(AJ_NAV_RAPIDA), OPC(AJ_TEX_MB), OPC(AJ_ESPACO),
      OPC(AJ_FPS_UI), OPC(AJ_DIAGNOSTICO),
  SEC("Salvar preferências de interface", "Para restaurar depois nos guias", "aj_bookmark"),
    OPC(AJ_SALVAR_UI),

  SEC("Addons e fontes", "Addons, debrid e como o Nuvio escolhe a fonte", "aj_puzzle"),
    ROT("Addons"),
      OPC(AJ_ADDONS), OPC(AJ_ADDONS_PRINCIPAL), OPC(AJ_BUSCA_CINEMETA),
    ROT("Escolha da fonte"),
      OPC(AJ_FILTROS_FONTES),

  SEC("Cartazes e conteúdo", "Cartaz em foco, arte, trailers e dados do título", "aj_clapperboard"),
    ROT("Cartaz em foco"),
      OPC(AJ_EXPANDIR), OPC(AJ_EXPANDIR_ATRASO), OPC(AJ_BORDA_FOCO), OPC(AJ_SOMBRA_FOCO), OPC(AJ_BORDA_FOCO_BUSCA),
      OPC(AJ_GRAD_CLASSICO), OPC(AJ_MURAL_TITULOS),
    ROT("Forma"),
      OPC(AJ_PROF), OPC(AJ_PROF_BRILHO),
    ROT("De onde vem a arte"),
      OPC(AJ_ADDON_FUNDO), OPC(AJ_ADDON_LOGO), OPC(AJ_COL_ARTE_CONTA), OPC(AJ_FANART_CHAVE),
    ROT("Trailers"),
      OPC(AJ_DET_TRAILER_AUTO),
      OPC(AJ_TRAILER_ASPECTO),
    ROT("Página do título"),
      OPC(AJ_DET_BLUR_NAO_VISTOS), OPC(AJ_SINOPSE_COMPLETA),
    ROT("Dados do título (TMDB)"),
      OPC(AJ_TMDB_LIGADO), OPC(AJ_TMDB_CHAVE), OPC(AJ_TMDB_IDIOMA), OPC(AJ_TMDB_ARTE), OPC(AJ_DET_META_EXT),

  SEC("Limpar biblioteca", "Tirar vários títulos da biblioteca de uma vez", "aj_library"),
    OPC(AJ_LIMPAR_BIB),

  SEC("Reprodução", "O que o player faz durante e depois do vídeo", "aj_circle-play"),
    ROT("Durante e depois"),
      OPC(AJ_PULAR_ABERTURA), OPC(AJ_PULAR_RESUMO), OPC(AJ_PULAR_CREDITOS),
      OPC(AJ_PROXIMO_AUTO), OPC(AJ_PROXIMO_CONTAGEM),
      OPC(AJ_CW_CONCLUIDO), OPC(AJ_CW_MINIMO),
      OPC(AJ_SAIDA_PLAYER), OPC(AJ_PROPORCAO_PADRAO), OPC(AJ_BRILHO_PLAYER), OPC(AJ_HDR_UI),
      OPC(AJ_LIMPAR_ESCOLHAS),
    ROT("Miniatura ao avançar"),
      OPC(AJ_SEEKR_CHAVE), OPC(AJ_SEEKR_TESTAR), OPC(AJ_SEEKR_FITA),

  SEC("Idiomas e legendas", "Idioma da interface, legenda e metadados", "aj_languages"),
#ifdef NV_TECLADO_SIS
    OPC(AJ_TECLADO_ANDROID),
#endif
    ROT("Idiomas"),
      OPC(AJ_IDIOMA), OPC(AJ_LEG_LINGUA), OPC(AJ_LEG_LINGUA2),
    ROT("Legenda"),
      OPC(AJ_LEG1_TAMANHO), OPC(AJ_LEG1_FONTE), OPC(AJ_LEG1_COR), OPC(AJ_LEG1_OPACIDADE),
      OPC(AJ_LEG1_FUNDO), OPC(AJ_LEG1_POSICAO), OPC(AJ_LEG1_BORDA), OPC(AJ_LEG1_COR_BORDA),
      OPC(AJ_LEG1_NEGRITO), OPC(AJ_LEG_CONTORNO_COR), OPC(AJ_LEG1_RESTAURAR),

  SEC("Conta e sobre", "Perfil, versão e registros", "aj_info"),
    ROT("Conta"),
      OPC(AJ_PERFIL_ATIVO), OPC(AJ_SYNC), OPC(AJ_SAIR),
    ROT("Aparência"),
      OPC(AJ_BOLHA_TRANSP),
    ROT("Sobre"),
      OPC(AJ_DICASCONTROLE),
    ROTS("App", ""), OPC(AJ_VERSAO_I), OPC(AJ_ATUALIZAR),
    ROTS("Registro", "para quem faz o app"),
      OPC(AJ_LOG_REDE), OPC(AJ_VELOCIDADE),
};
// A ordem dos SEC() acima: os tres guias abrem direto (layout, tamanhos, desempenho), depois as categorias.
// Tres colunas: guias | addons, cartazes, biblioteca | reproducao, idiomas, conta.
enum { AJN_GUIA_LAYOUT = 0, AJN_GUIA_TAMANHOS, AJN_GUIA_DESEMPENHO, AJN_GUIA_SALVAR,
       AJN_ADDONS, AJN_CARTAZES, AJN_BIBLIOTECA, AJN_REPRODUCAO, AJN_IDIOMAS, AJN_CONTA, AJN_N };
#define AJ_N_TELA (int)(sizeof TELA / sizeof *TELA)
#define AJ_MAX_SECOES 16

// Texto exibido no painel ao selecionar uma categoria. Mesma ordem dos SECs.
static const char *SECAO_AJUDA[] = {
  "Muda o layout e a aparência vendo o resultado.",
  "Muda o tamanho de cada parte da tela vendo o resultado.",
  "Resolução, efeitos e memória de imagens, com um teste do aparelho.",
  "Guarda a aparência de agora. Com ela guardada, os guias passam a ter \"Restaurar esta página\".",
  "Addons, debrid e como o Nuvio escolhe e confere a fonte.",
  "Cartaz em foco, arte, trailers e dados do título (TMDB).",
  "Escolhe títulos da biblioteca e tira todos de uma vez.",
  "Saltar abertura e créditos, próximo episódio, proporção e miniaturas.",
  "Idioma do app, da legenda e dos metadados, e o estilo da legenda.",
  "Perfil, versão instalada, atualização e envio de registros.",
};

// AVANCADA = vem depois do MAIS() da propria categoria. Calculado uma vez em
// montarTela (ajustes.c); a busca e os atalhos perguntam por aqui.
static unsigned char uxAvancadaTab[AJ_N];
static void montarTela(void);
static int uxAvancada(int op) {
  montarTela();
  return op >= 0 && op < AJ_N && uxAvancadaTab[op];
}
