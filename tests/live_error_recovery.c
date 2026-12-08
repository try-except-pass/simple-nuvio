// Exercise the real app recovery action, including Android's unknown buffer end.
#define SDL_MAIN_HANDLED
#include "../src/app.c"
#include <assert.h>
static int aberto=1, erro=1, comVideo=1, falha, pronto=1, limpezas;
static double fimBuffer;
int player_aberto(void){return aberto;}
int player_fonte_falhou(void){return erro;}
int player_tem_video(void){return comVideo;}
int video_falhou(void){return falha;}
int video_pronto(void){return pronto;}
double video_buffer_fim(void){return fimBuffer;}
void player_limpar_erro_fonte(void){erro=0;limpezas++;}
static void verificar(int esperado){
  erro=1;int antes=limpezas;recuperarErroFonte();
  assert(limpezas==antes+esperado && erro==!esperado);
}
int main(void){
  verificar(0);            // no measured buffer yet
  fimBuffer=2;
  pronto=0;verificar(0);pronto=1; // audio without READY video cannot dismiss it
  falha=1;verificar(0);falha=0;
  comVideo=0;verificar(0);comVideo=1; // unrelated trailer cannot dismiss this session
  aberto=0;verificar(0);aberto=1;
  verificar(1);
  puts("PASS: playing video with a measured buffer clears a stale source error");
}
