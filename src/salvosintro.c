// The "CH+" key glyph. See salvosintro.h.
#include "salvosintro.h"
#include "gfx.h"
#include "text.h"

// O BOTAO, DESENHADO, ao lado da frase que o nomeia.
//
// So o nome nao basta numa TV: "CH+" e um rocker que nem todo mundo associa a
// palavra. O desenho responde antes da leitura — e e o que o dono pediu ao
// perguntar pela imagem do aviso.
//
// Uma forma so em todas as plataformas (dono: "padronizar ... o ch+"): a
// pastilha neutra com o rotulo "CH+". Antes eram tres desenhos — o botao azul
// da LG, o rocker da Samsung e esta pastilha no Android.
void sintro_tecla_atalho(float x, float y, float lado, float a) {
  float h = lado * 0.56f;
  GfxRect corpo = { x, y + (lado - h) * 0.5f, lado, h };
  GfxRect tecla = { corpo.x + 3.0f, corpo.y + 3.0f, corpo.w - 6.0f, corpo.h - 6.0f };
  gfx_cor(corpo, 0.42f, 0.16f, 0.17f, 0.20f, a);
  gfx_cor(tecla, 0.40f, 0.26f, 0.32f, 0.33f, a);
  { TxtLinha t = txt_linha(TXT_MINI, "CH+", 240, 242, 248, 255);
    txt_desenhar_alpha(t, tecla.x + (tecla.w - (float)t.w) * 0.5f,
                       tecla.y + (tecla.h - (float)t.h) * 0.5f, a); }
}
