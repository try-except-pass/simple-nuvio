#include "jpegrapido.h"
#include "sdlcompat.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>


#include <dlfcn.h>
#include <setjmp.h>
#include <pthread.h>
#include <stddef.h>
// O CABECALHO CERTO PARA CADA BIBLIOTECA. Na TV a .so.62 tem o layout 6b, e
// o cabecalho vendorado diz JPEG_LIB_VERSION 62; no Mac a libjpeg do brew e
// API 8 e o cabecalho e o do proprio brew. Trocar um pelo outro da
// "Wrong JPEG library version" na jpeg_CreateDecompress — que este modulo
// pega e responde com NULL, sem derrubar nada.
#include "vendor/jpeg62/jpeglib.h"

typedef struct jpeg_error_mgr *(*FnStdError)(struct jpeg_error_mgr *);
typedef void (*FnCreate)(j_decompress_ptr, int, size_t);
typedef void (*FnStdioSrc)(j_decompress_ptr, FILE *);
typedef int  (*FnReadHeader)(j_decompress_ptr, boolean);
typedef boolean (*FnStart)(j_decompress_ptr);
typedef JDIMENSION (*FnScanlines)(j_decompress_ptr, JSAMPARRAY, JDIMENSION);
typedef boolean (*FnFinish)(j_decompress_ptr);
typedef void (*FnDestroy)(j_decompress_ptr);
typedef void (*FnCalc)(j_decompress_ptr);
typedef void (*FnCreateC)(j_compress_ptr, int, size_t);
typedef void (*FnC)(j_compress_ptr);
typedef void (*FnQuality)(j_compress_ptr, int, boolean);
typedef void (*FnStartC)(j_compress_ptr, boolean);
typedef JDIMENSION (*FnWrite)(j_compress_ptr, JSAMPARRAY, JDIMENSION);

static struct {
  void *h;
  FnStdError stdError; FnCreate create; FnStdioSrc stdioSrc; FnReadHeader readHeader;
  FnStart start; FnScanlines scanlines; FnFinish finish; FnDestroy destroy; FnCalc calc;
  FnCreateC createC; FnC setDefaults; FnQuality setQuality; FnStartC startC;
  FnWrite write; FnC finishC, destroyC;
  int tentado, ok, okSave;
} lib;
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;

static void *sym(const char *n) { return lib.h ? dlsym(lib.h, n) : NULL; }

static int abrir(void) {
  pthread_mutex_lock(&trava);
  if (!lib.tentado) {
    static const char *NOMES[] = {
      "libjpeg.so.62", "/usr/lib/libjpeg.so.62",
      NULL };
    int i;
    lib.tentado = 1;
    for (i = 0; NOMES[i] && !lib.h; i++) lib.h = dlopen(NOMES[i], RTLD_NOW | RTLD_LOCAL);
    if (lib.h) {
      lib.stdError   = (FnStdError)sym("jpeg_std_error");
      lib.create     = (FnCreate)sym("jpeg_CreateDecompress");
      lib.stdioSrc   = (FnStdioSrc)sym("jpeg_stdio_src");
      lib.readHeader = (FnReadHeader)sym("jpeg_read_header");
      lib.start      = (FnStart)sym("jpeg_start_decompress");
      lib.scanlines  = (FnScanlines)sym("jpeg_read_scanlines");
      lib.finish     = (FnFinish)sym("jpeg_finish_decompress");
      lib.destroy    = (FnDestroy)sym("jpeg_destroy_decompress");
      lib.calc       = (FnCalc)sym("jpeg_calc_output_dimensions");
      lib.ok = lib.stdError && lib.create && lib.stdioSrc && lib.readHeader &&
               lib.start && lib.scanlines && lib.finish && lib.destroy && lib.calc;
      lib.createC     = (FnCreateC)sym("jpeg_CreateCompress");
      lib.setDefaults = (FnC)sym("jpeg_set_defaults");
      lib.setQuality  = (FnQuality)sym("jpeg_set_quality");
      lib.startC      = (FnStartC)sym("jpeg_start_compress");
      lib.write       = (FnWrite)sym("jpeg_write_scanlines");
      lib.finishC     = (FnC)sym("jpeg_finish_compress");
      lib.destroyC    = (FnC)sym("jpeg_destroy_compress");
      lib.okSave = lib.ok && lib.createC && lib.setDefaults && lib.setQuality && lib.startC &&
                   lib.write && lib.finishC && lib.destroyC;
    }
    printf("[jpeg] decode escalado: %s\n", lib.ok ? "libjpeg do sistema aberta" : "sem libjpeg, fica o IMG_Load");
    fflush(stdout);
  }
  pthread_mutex_unlock(&trava);
  return lib.ok;
}

// ERRO DA libjpeg E longjmp, como manda o manual: error_exit nao pode voltar.
// O jmp_buf mora junto do cinfo, um por decode, entao dois fios de decode nao
// se atropelam.
typedef struct { struct jpeg_error_mgr pub; jmp_buf salto; } ErroSalto;
static void erroSai(j_common_ptr cinfo) {
  ErroSalto *e = (ErroSalto *)cinfo->err;
  // A mensagem fica no log uma vez por arquivo: e a unica pista de que uma
  // arte caiu no caminho lento. Sem credencial nenhuma numa url de arte.
  { char msg[JMSG_LENGTH_MAX];
    (*cinfo->err->format_message)(cinfo, msg);
    printf("[jpeg] %s\n", msg); fflush(stdout); }
  longjmp(e->salto, 1);
}
static void semSaida(j_common_ptr cinfo) { (void)cinfo; }   // avisos: silencio

static SDL_Surface *carregarDeFILE(FILE *f, int largMax,
                                   int *larguraOriginal, int *alturaOriginal) {
  struct jpeg_decompress_struct cinfo;
  ErroSalto erro;
  SDL_Surface * volatile s = NULL;   /* volatile: sobrevive ao longjmp */
  unsigned char magia[2];
  // So JPEG entra: PNG e WebP seguem pelos leitores de sempre.
  if (fread(magia, 1, 2, f) != 2 || magia[0] != 0xFF || magia[1] != 0xD8) { fclose(f); return NULL; }
  rewind(f);

  memset(&cinfo, 0, sizeof cinfo);
  cinfo.err = lib.stdError(&erro.pub);
  erro.pub.error_exit = erroSai;
  erro.pub.output_message = semSaida;
  if (setjmp(erro.salto)) {
    lib.destroy(&cinfo);
    fclose(f);
    if (s) SDL_FreeSurface(s);
    return NULL;
  }
  lib.create(&cinfo, JPEG_LIB_VERSION, sizeof(struct jpeg_decompress_struct));
  lib.stdioSrc(&cinfo, f);
  lib.readHeader(&cinfo, TRUE);
  if (larguraOriginal) *larguraOriginal = (int)cinfo.image_width;
  if (alturaOriginal) *alturaOriginal = (int)cinfo.image_height;

  // A MAIOR REDUCAO QUE AINDA COBRE O PEDIDO: 1/2 enquanto a metade for >=
  // largMax, e assim por diante ate 1/8. Um 1920 pedido a 736 sai 960; pedido
  // a 1920 sai inteiro; um 500 pedido a 256 sai inteiro (250 nao cobriria).
  cinfo.scale_num = 1; cinfo.scale_denom = 1;
  while (cinfo.scale_denom < 8 &&
         (int)((cinfo.image_width + cinfo.scale_denom * 2 - 1) / (cinfo.scale_denom * 2)) >= largMax)
    cinfo.scale_denom *= 2;
  // Bytes R,G,B,A na memoria = SDL_PIXELFORMAT_ABGR8888, o formato de toda
  // textura do app: nada a converter depois. JCS_EXT_RGBA existe na turbo
  // desde a 1.1 — a .so.62 da TV e 1.5.
  cinfo.out_color_space = JCS_EXT_RGBA;
  // Mais barato onde nao se ve: o DCT rapido e o upsampling simples custam
  // menos e a diferenca some numa arte que ainda vai ser reduzida. Em escala
  // 1:1 (o heroi de 1920) fica o decode de sempre, pixel por pixel.
  // The same when the caller still has to reduce what comes out (1920 for a 1280 spotlight).
  if (cinfo.scale_denom > 1 || (int)cinfo.image_width > largMax) { cinfo.dct_method = JDCT_IFAST; cinfo.do_fancy_upsampling = FALSE; }
  lib.calc(&cinfo);

  s = nv_superficie(0, (int)cinfo.output_width, (int)cinfo.output_height, 32,
                    SDL_PIXELFORMAT_ABGR8888);
  if (!s) { lib.destroy(&cinfo); fclose(f); return NULL; }
  lib.start(&cinfo);
  if (cinfo.output_components != 4) {   // a biblioteca recusou o RGBA: nao arrisca
    lib.destroy(&cinfo); fclose(f); SDL_FreeSurface(s); return NULL;
  }
  while (cinfo.output_scanline < cinfo.output_height) {
    JSAMPROW linha = (JSAMPROW)((unsigned char *)s->pixels + (size_t)cinfo.output_scanline * (size_t)s->pitch);
    lib.scanlines(&cinfo, &linha, 1);
  }
  lib.finish(&cinfo);
  lib.destroy(&cinfo);
  fclose(f);
  return s;
}

SDL_Surface *jpeg_rapido_carregar(const char *caminho, int largMax,
                                  int *larguraOriginal, int *alturaOriginal) {
  FILE *f;
  if (larguraOriginal) *larguraOriginal = 0;
  if (alturaOriginal) *alturaOriginal = 0;
  if (!caminho || largMax < 1) return NULL;
  if (!abrir()) return NULL;
  f = fopen(caminho, "rb");
  if (!f) return NULL;
  return carregarDeFILE(f, largMax, larguraOriginal, alturaOriginal);
}

// OS BYTES DO DOWNLOAD, SEM PASSAR PELO DISCO (22/09/2026). No LG o fio de
// rede agora entrega o corpo ao decode na hora e a gravacao no cache vai para
// um fio de fundo (tex_cache.c, filaGrav). fmemopen e nao jpeg_mem_src: a
// .so.62 da TV e ABI 6b, onde jpeg_mem_src nao e garantido; o stdio_src de
// sempre le do FILE de memoria igual le do arquivo. So JPEG: PNG e WebP tem
// leitores proprios na memoria (IMG_Load_RW, webp_carregar_larg_mem).
SDL_Surface *jpeg_rapido_carregar_mem(const unsigned char *dados, size_t n, int largMax,
                                      int *larguraOriginal, int *alturaOriginal) {
  FILE *f;
  if (larguraOriginal) *larguraOriginal = 0;
  if (alturaOriginal) *alturaOriginal = 0;
  if (!dados || n < 16 || largMax < 1 || dados[0] != 0xFF || dados[1] != 0xD8) return NULL;
  if (!abrir()) return NULL;
  f = fmemopen((void *)dados, n, "rb");
  if (!f) return NULL;
  return carregarDeFILE(f, largMax, larguraOriginal, alturaOriginal);
}

// The library's output, into memory that grows (jpeg_mem_dest is not sure to exist in the TV's version).
typedef struct { struct jpeg_destination_mgr pub; unsigned char *b; size_t cap, n; } MemDest;
static void destInit(j_compress_ptr c) { (void)c; }
static boolean destFull(j_compress_ptr c) {
  MemDest *d = (MemDest *)c->dest;
  unsigned char *b = realloc(d->b, d->cap * 2);
  if (!b) { (*c->err->error_exit)((j_common_ptr)c); return FALSE; }
  d->b = b;
  d->pub.next_output_byte = b + d->cap; d->pub.free_in_buffer = d->cap;
  d->cap *= 2;
  return TRUE;
}
static void destEnd(j_compress_ptr c) { MemDest *d = (MemDest *)c->dest; d->n = d->cap - d->pub.free_in_buffer; }

unsigned char *jpeg_save_mem(const unsigned char *rgba, int w, int h, int pitch, size_t *size) {
  struct jpeg_compress_struct cinfo;
  ErroSalto erro;
  MemDest dest;
  if (size) *size = 0;
  if (!rgba || w < 1 || h < 1 || !size || !abrir() || !lib.okSave) return NULL;
  memset(&dest, 0, sizeof dest);
  dest.cap = 256 * 1024;
  if (!(dest.b = malloc(dest.cap))) return NULL;
  dest.pub.init_destination = destInit; dest.pub.empty_output_buffer = destFull; dest.pub.term_destination = destEnd;
  dest.pub.next_output_byte = dest.b; dest.pub.free_in_buffer = dest.cap;
  memset(&cinfo, 0, sizeof cinfo);
  cinfo.err = lib.stdError(&erro.pub);
  erro.pub.error_exit = erroSai;
  erro.pub.output_message = semSaida;
  if (setjmp(erro.salto)) {
    lib.destroyC(&cinfo);
    free(dest.b);
    return NULL;
  }
  lib.createC(&cinfo, JPEG_LIB_VERSION, sizeof(struct jpeg_compress_struct));
  cinfo.dest = &dest.pub;
  cinfo.image_width = (JDIMENSION)w; cinfo.image_height = (JDIMENSION)h;
  cinfo.input_components = 4; cinfo.in_color_space = JCS_EXT_RGBA;
  lib.setDefaults(&cinfo);
  lib.setQuality(&cinfo, 92, TRUE);
  cinfo.comp_info[0].h_samp_factor = cinfo.comp_info[0].v_samp_factor = 1;   // colour at full size: titles in red do not smear
  lib.startC(&cinfo, TRUE);
  while (cinfo.next_scanline < cinfo.image_height) {
    JSAMPROW row = (JSAMPROW)(rgba + (size_t)cinfo.next_scanline * (size_t)pitch);
    lib.write(&cinfo, &row, 1);
  }
  lib.finishC(&cinfo);
  lib.destroyC(&cinfo);
  *size = dest.n;
  return dest.b;
}
