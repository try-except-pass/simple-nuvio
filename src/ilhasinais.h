// OS SINAIS DA ILHA DO RELOGIO — quem liga o que o app ja sabe aos avisos da
// pilula (ilha.h). Mockup aprovado pelo dono em 02/10 (design/ilha), listas
// (a) e (b) de design/ilha/oportunidades.md.
//
// POR QUE UM MODULO SO: cada sinal mora num lugar (traktauth.c,
// debrid.c, sync.c, perfis.c, rede.c, addons.c), e espalhar "uma vez por
// evento" por todos eles seria ensinar cada um a falar com a ilha e a lembrar
// do que ja disse. Aqui fica a SONDAGEM (barata: leitura de estado, sem rede,
// no maximo a cada 2 s) e a memoria do que ja foi dito; os modulos so expoem o
// estado que ja tinham. Tambem e daqui que sai o que cada botao de modal faz.
//
// O QUE ESTA LIGADO (texto, tipo, prazo e chave do mockup):
//   Trakt desconectado  ERRO    9 s "trakt"         modal Reconectar / Depois
//   sync falhou         ERRO    6 s "sync"          uma vez por falha (rearma no ok)
//   sincronizando       atividade, so depois de 3 s rodando
//   perfil trocado      INFO    3 s "perfil"        com o rosto do perfil
//   sem internet        ERRO   fica "rede"          ate voltar
//   internet de volta   OK      3 s "rede"          a mesma chave: troca no lugar
//   addon fora do ar    ERRO    6 s "addon:<nome>"  uma vez por queda do addon
//
// Os da CENTRAL (episodio novo, aviso do dono, queda) moram em avisos.c
// (anunciarItem).
//
// FIO PRINCIPAL.
#ifndef NV_ILHASINAIS_H
#define NV_ILHASINAIS_H
#include <SDL2/SDL.h>

// Uma vez no arranque: liga o ouvinte da saude da rede (rede_avisar_saude).
void ilhasinais_iniciar(void);
// Por quadro, em qualquer tela (dentro do player tambem: o aviso espera na
// fila e aparece quando a pilula voltar). Le os estados e executa os botoes.
void ilhasinais_passo(Uint32 agora);
// app.c: o perfil acabou de trocar (o `trocou` da escolha de perfil).
void ilhasinais_perfil_trocado(void);

#endif
