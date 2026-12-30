#include <SDL.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "../utils/arena.h"
#include "board.h"

/* todas as medidas sao em pixels do jogo original */
#define ESCALA   2
#define CELULA   16
#define GRADE_X  12
#define GRADE_Y  55
#define ROSTO_Y  15
#define ROSTO_L  26

typedef enum { MENU, PRONTO, JOGANDO, PERDEU, VENCEU } estado_t;
typedef enum { SORRISO, SURPRESO, MORTO, OCULOS } rosto_t;

typedef struct {
	board_t b;
	arena_t *arena;
	estado_t estado;
	int largura, altura, minas;
	int boom_x, boom_y;	/* mina que foi clicada */
	Uint32 inicio;
	int tempo;
} jogo_t;

static SDL_Renderer *ren;

static const SDL_Color CINZA  = {192, 192, 192, 255};
static const SDL_Color ESCURO = {128, 128, 128, 255};
static const SDL_Color BRANCO = {255, 255, 255, 255};
static const SDL_Color PRETO  = {0, 0, 0, 255};
static const SDL_Color VERM   = {255, 0, 0, 255};
static const SDL_Color APAGADO = {90, 0, 0, 255};
static const SDL_Color AMARELO = {255, 255, 0, 255};

static const SDL_Color CORES_NUMEROS[9] = {
	{0, 0, 0, 255},     {0, 0, 255, 255},   {0, 128, 0, 255},
	{255, 0, 0, 255},   {0, 0, 128, 255},   {128, 0, 0, 255},
	{0, 128, 128, 255}, {0, 0, 0, 255},     {128, 128, 128, 255}
};

/* digitos 1..8, 7x9; cada byte e uma linha, bit 6 = coluna esquerda */
static const Uint8 DIGITOS[8][9] = {
	{0x0C, 0x1C, 0x3C, 0x0C, 0x0C, 0x0C, 0x0C, 0x3F, 0x3F},
	{0x3E, 0x7F, 0x63, 0x07, 0x1E, 0x38, 0x70, 0x7F, 0x7F},
	{0x7E, 0x7F, 0x03, 0x1E, 0x1E, 0x03, 0x03, 0x7F, 0x7E},
	{0x0E, 0x1E, 0x36, 0x66, 0x7F, 0x7F, 0x06, 0x06, 0x06},
	{0x7F, 0x7F, 0x60, 0x7E, 0x7F, 0x03, 0x03, 0x7F, 0x7E},
	{0x3E, 0x7E, 0x60, 0x7E, 0x7F, 0x63, 0x63, 0x7F, 0x3E},
	{0x7F, 0x7F, 0x03, 0x06, 0x06, 0x0C, 0x0C, 0x18, 0x18},
	{0x3E, 0x7F, 0x63, 0x3E, 0x3E, 0x63, 0x63, 0x7F, 0x3E}
};

/* ---------- primitivas ---------- */

static void ret(int x, int y, int w, int h, SDL_Color c)
{
	SDL_Rect r = {x * ESCALA, y * ESCALA, w * ESCALA, h * ESCALA};

	SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, 255);
	SDL_RenderFillRect(ren, &r);
}

/* moldura 3D: cima/esquerda numa cor, baixo/direita na outra */
static void moldura(int x, int y, int w, int h, int esp,
		    SDL_Color cima, SDL_Color baixo)
{
	for (int i = 0; i < esp; i++) {
		ret(x + i, y + i, w - 2 * i - 1, 1, cima);
		ret(x + i, y + i, 1, h - 2 * i - 1, cima);
		ret(x + i + 1, y + h - 1 - i, w - 2 * i - 1, 1, baixo);
		ret(x + w - 1 - i, y + i + 1, 1, h - 2 * i - 1, baixo);
	}
}

static void circulo(int cx, int cy, int raio, SDL_Color c)
{
	for (int y = -raio; y <= raio; y++)
		for (int x = -raio; x <= raio; x++)
			if (x * x + y * y <= raio * raio + raio / 2)
				ret(cx + x, cy + y, 1, 1, c);
}

/* ---------- contadores de 7 segmentos (13x23 por digito) ---------- */

static void digito_lcd(int x, int y, int v)
{
	/* bits: 0=a 1=b 2=c 3=d 4=e 5=f 6=g ; v == 10 e o sinal de menos */
	static const Uint8 SEG[11] = {
		0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F, 0x40
	};
	static const SDL_Rect POS[7] = {
		{2, 1, 9, 3},  {9, 3, 3, 8},  {9, 12, 3, 8}, {2, 19, 9, 3},
		{1, 12, 3, 8}, {1, 3, 3, 8},  {2, 10, 9, 3}
	};

	ret(x, y, 13, 23, PRETO);
	for (int i = 0; i < 7; i++)
		ret(x + POS[i].x, y + POS[i].y, POS[i].w, POS[i].h,
		    (SEG[v] >> i & 1) ? VERM : APAGADO);
}

static void contador(int x, int y, int n)
{
	if (n > 999)
		n = 999;
	if (n < -99)
		n = -99;

	int m = abs(n);

	digito_lcd(x, y, n < 0 ? 10 : m / 100);
	digito_lcd(x + 13, y, m / 10 % 10);
	digito_lcd(x + 26, y, m % 10);
	moldura(x - 1, y - 1, 41, 25, 1, ESCURO, BRANCO);
}

/* ---------- sprites ---------- */

static void rosto(int x, int y, rosto_t tipo, bool apertado)
{
	ret(x, y, ROSTO_L, ROSTO_L, ESCURO);
	ret(x + 1, y + 1, 24, 24, CINZA);
	if (!apertado)
		moldura(x + 1, y + 1, 24, 24, 2, BRANCO, ESCURO);

	int cx = x + 13 + apertado;
	int cy = y + 13 + apertado;

	circulo(cx, cy, 8, PRETO);
	circulo(cx, cy, 7, AMARELO);

	if (tipo == MORTO) {
		for (int lado = -3; lado <= 3; lado += 6)
			for (int i = -1; i <= 1; i++) {
				ret(cx + lado + i, cy - 3 + i, 1, 1, PRETO);
				ret(cx + lado + i, cy - 3 - i, 1, 1, PRETO);
			}
	} else if (tipo == OCULOS) {
		ret(cx - 7, cy - 4, 15, 1, PRETO);
		ret(cx - 5, cy - 3, 4, 3, PRETO);
		ret(cx + 2, cy - 3, 4, 3, PRETO);
	} else {
		ret(cx - 3, cy - 3, 2, 2, PRETO);
		ret(cx + 2, cy - 3, 2, 2, PRETO);
	}

	if (tipo == SURPRESO) {
		circulo(cx, cy + 3, 2, PRETO);
		circulo(cx, cy + 3, 1, AMARELO);
	} else if (tipo == MORTO) {
		ret(cx - 2, cy + 3, 5, 1, PRETO);
		ret(cx - 3, cy + 4, 1, 1, PRETO);
		ret(cx + 3, cy + 4, 1, 1, PRETO);
	} else {
		ret(cx - 2, cy + 4, 5, 1, PRETO);
		ret(cx - 3, cy + 3, 1, 1, PRETO);
		ret(cx + 3, cy + 3, 1, 1, PRETO);
	}
}

static void bandeira(int x, int y)
{
	ret(x + 7, y + 3, 2, 2, VERM);
	ret(x + 5, y + 4, 4, 4, VERM);
	ret(x + 4, y + 5, 4, 2, VERM);
	ret(x + 8, y + 8, 1, 3, PRETO);		/* mastro */
	ret(x + 6, y + 11, 5, 1, PRETO);	/* base */
	ret(x + 4, y + 12, 9, 2, PRETO);
}

static void mina(int x, int y)
{
	ret(x + 8, y + 2, 1, 13, PRETO);
	ret(x + 2, y + 8, 13, 1, PRETO);
	ret(x + 4, y + 4, 1, 1, PRETO);
	ret(x + 12, y + 4, 1, 1, PRETO);
	ret(x + 4, y + 12, 1, 1, PRETO);
	ret(x + 12, y + 12, 1, 1, PRETO);
	circulo(x + 8, y + 8, 4, PRETO);
	ret(x + 6, y + 6, 2, 2, BRANCO);
}

static void numero(int x, int y, int n)
{
	for (int l = 0; l < 9; l++)
		for (int c = 0; c < 7; c++)
			if (DIGITOS[n - 1][l] >> (6 - c) & 1)
				ret(x + 5 + c, y + 4 + l, 1, 1, CORES_NUMEROS[n]);
}

/* ---------- celulas ---------- */

static void celula_fechada(int x, int y)
{
	ret(x, y, CELULA, CELULA, CINZA);
	moldura(x, y, CELULA, CELULA, 2, BRANCO, ESCURO);
}

static void celula_aberta(int x, int y, SDL_Color fundo)
{
	ret(x, y, CELULA, CELULA, fundo);
	ret(x, y, CELULA, 1, ESCURO);
	ret(x, y, 1, CELULA, ESCURO);
}

static void desenhar_celula(const jogo_t *j, int cx, int cy, bool apertada)
{
	const cell_t *c = board_get_cell(&j->b, cx, cy);
	int x = GRADE_X + cx * CELULA;
	int y = GRADE_Y + cy * CELULA;

	if (j->estado == PERDEU && c->tem_bandeira && !c->tem_mina) {
		celula_aberta(x, y, CINZA);	/* bandeira errada */
		mina(x, y);
		for (int i = 0; i < 11; i++) {
			ret(x + 3 + i, y + 3 + i, 2, 1, VERM);
			ret(x + 12 - i, y + 3 + i, 2, 1, VERM);
		}
	} else if (c->tem_bandeira) {
		celula_fechada(x, y);
		bandeira(x, y);
	} else if (j->estado == PERDEU && c->tem_mina) {
		bool boom = cx == j->boom_x && cy == j->boom_y;

		celula_aberta(x, y, boom ? VERM : CINZA);
		mina(x, y);
	} else if (c->revelada) {
		celula_aberta(x, y, CINZA);
		if (c->minas_vizinhas > 0)
			numero(x, y, c->minas_vizinhas);
	} else if (apertada) {
		celula_aberta(x, y, CINZA);
	} else {
		celula_fechada(x, y);
	}
}

/* ---------- logica da janela ---------- */

static int largura_janela(const jogo_t *j)
{
	return j->largura * CELULA + 20;
}

static int altura_janela(const jogo_t *j)
{
	return j->altura * CELULA + 63;
}

static void novo_jogo(jogo_t *j)
{
	if (j->b.celulas)
		hashmap_destroy(j->b.celulas);
	arena_reset(j->arena);

	if (!board_init(&j->b, j->arena, j->largura, j->altura, j->minas)) {
		fprintf(stderr, "rawmine: board_init falhou\n");
		exit(1);
	}
	board_place_mines(&j->b);
	board_calcular_vizinhos(&j->b);

	j->estado = PRONTO;
	j->tempo = 0;
	j->boom_x = j->boom_y = -1;
}

/* como no original, o primeiro clique nunca explode */
static void mover_mina(jogo_t *j, cell_t *c)
{
	cell_t *livre;

	do {
		livre = board_get_cell(&j->b, rand() % j->largura,
				       rand() % j->altura);
	} while (livre->tem_mina || livre == c);

	livre->tem_mina = true;
	c->tem_mina = false;
	board_calcular_vizinhos(&j->b);
}

static int bandeiras(const jogo_t *j)
{
	int n = 0;

	for (int y = 0; y < j->altura; y++)
		for (int x = 0; x < j->largura; x++)
			n += board_get_cell(&j->b, x, y)->tem_bandeira;
	return n;
}

static void abrir(jogo_t *j, int x, int y)
{
	cell_t *c = board_get_cell(&j->b, x, y);

	if (c->revelada || c->tem_bandeira)
		return;

	if (j->estado == PRONTO) {
		if (c->tem_mina)
			mover_mina(j, c);
		j->estado = JOGANDO;
		j->inicio = SDL_GetTicks();
		j->tempo = 1;
	}

	if (board_reveal_cell(&j->b, x, y) == 1) {
		j->estado = PERDEU;
		j->boom_x = x;
		j->boom_y = y;
	} else if (board_check_win(&j->b)) {
		j->estado = VENCEU;
		for (int cy = 0; cy < j->altura; cy++)
			for (int cx = 0; cx < j->largura; cx++) {
				cell_t *m = board_get_cell(&j->b, cx, cy);

				m->tem_bandeira = m->tem_mina;
			}
	}
}

/* converte pixel do jogo em coordenada da grade */
static bool na_grade(const jogo_t *j, int mx, int my, int *x, int *y)
{
	if (mx < GRADE_X || my < GRADE_Y)
		return false;
	*x = (mx - GRADE_X) / CELULA;
	*y = (my - GRADE_Y) / CELULA;
	return *x < j->largura && *y < j->altura;
}

static bool no_rosto(const jogo_t *j, int mx, int my)
{
	SDL_Point p = {mx, my};
	SDL_Rect r = {(largura_janela(j) - ROSTO_L) / 2, ROSTO_Y,
		      ROSTO_L, ROSTO_L};

	return SDL_PointInRect(&p, &r);
}
static const SDL_Rect BOTOES[3] = {
	{32, 40, 100, 30}, {32, 90, 100, 30}, {32, 140, 100, 30}
};

static const int NIVEIS[3][3] = {
	{9, 9, 10}, {16, 16, 40}, {30, 16, 99}
};

static void desenhar_menu(const jogo_t *j)
{
	ret(0, 0, largura_janela(j), altura_janela(j), CINZA);

	for (int i = 0; i < 3; i++) {
		SDL_Rect r = BOTOES[i];

		moldura(r.x, r.y, r.w, r.h, 2, BRANCO, ESCURO);
		numero(r.x + 42, r.y + 7, i + 1);
	}
	SDL_RenderPresent(ren);
}
static void desenhar(const jogo_t *j, bool segurando, int mx, int my)
{
	int w = largura_janela(j);
	int h = altura_janela(j);
	int px = -1, py = -1;
	bool ativo = j->estado == PRONTO || j->estado == JOGANDO;
	bool na_celula = segurando && ativo && na_grade(j, mx, my, &px, &py);
	
	if(j->estado==MENU) {
		desenhar_menu(j);return;
	}
	ret(0, 0, w, h, CINZA);
	ret(0, 0, w, 3, BRANCO);
	ret(0, 0, 3, h, BRANCO);

	/* painel superior e moldura do campo, ambos afundados */
	moldura(9, 9, w - 14, 37, 2, ESCURO, BRANCO);
	moldura(9, 52, w - 14, j->altura * CELULA + 6, 3, ESCURO, BRANCO);

	contador(17, 17, j->minas - bandeiras(j));
	contador(w - 54, 17, j->tempo);

	rosto_t r = j->estado == PERDEU ? MORTO :
		    j->estado == VENCEU ? OCULOS :
		    na_celula ? SURPRESO : SORRISO;

	rosto((w - ROSTO_L) / 2, ROSTO_Y, r, segurando && no_rosto(j, mx, my));

	for (int y = 0; y < j->altura; y++)
		for (int x = 0; x < j->largura; x++)
			desenhar_celula(j, x, y,
					na_celula && x == px && y == py);

	SDL_RenderPresent(ren);
}

static void dificuldade(jogo_t *j, SDL_Window *win,
			int largura, int altura, int minas)
{
	j->largura = largura;
	j->altura = altura;
	j->minas = minas;
	novo_jogo(j);

	SDL_SetWindowSize(win, largura_janela(j) * ESCALA,
			  altura_janela(j) * ESCALA);
	SDL_SetWindowPosition(win, SDL_WINDOWPOS_CENTERED,
			      SDL_WINDOWPOS_CENTERED);
}

int main(int argc, char **argv)
{
	(void)argc;
	(void)argv;

	if (SDL_Init(SDL_INIT_VIDEO) < 0) {
		fprintf(stderr, "rawmine: SDL_Init: %s\n", SDL_GetError());
		return 1;
	}
	srand((unsigned int)time(NULL));

	jogo_t j = {0};

	j.arena = arena_init(2 * 1024 * 1024);
	if (!j.arena) {
		fprintf(stderr, "rawmine: sem memoria\n");
		return 1;
	}

	SDL_Window *win = SDL_CreateWindow("Campo Minado",
			SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
			1, 1, SDL_WINDOW_SHOWN);
	if (!win) {
		fprintf(stderr, "rawmine: SDL_CreateWindow: %s\n",
			SDL_GetError());
		return 1;
	}
	ren = SDL_CreateRenderer(win, -1, 0);
	if (!ren) {
		fprintf(stderr, "rawmine: SDL_CreateRenderer: %s\n",
			SDL_GetError());
		return 1;
	}
	/* o clique que foca a janela tambem conta (macOS) */
	SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1");

	dificuldade(&j, win, 9, 9, 10);
	j.estado=MENU;
	bool rodando = true;
	bool segurando = false;
	SDL_Event e;

	while (rodando) {
		while (SDL_PollEvent(&e)) {
			int x, y;

			if (e.type == SDL_QUIT) {
				rodando = false;
			} else if (e.type == SDL_KEYDOWN) {
				SDL_Keycode k = e.key.keysym.sym;

				if (k == SDLK_1)
					dificuldade(&j, win, 9, 9, 10);
				else if (k == SDLK_2)
					dificuldade(&j, win, 16, 16, 40);
				else if (k == SDLK_3)
					dificuldade(&j, win, 30, 16, 99);
				else if (k == SDLK_F2 || k == SDLK_n)
					novo_jogo(&j);
				else if(j.estado==MENU) {
					if(e.type!=SDL_MOUSEBUTTONUP||e.button.button!=SDL_BUTTON_LEFT) continue;

					SDL_Point p ={e.button.x/ESCALA, e.button.y \ ESCALA};
					for(int i = 0 ; i<3;i++)
						if(SDL_PointInRect(&p, &BOTOES[i])) {
							dificuldade(&j,win,NIVEIS[i][0], NIVEIS[i][1], NIVEIS[i][2]);
							break;
						}
				}
			} else if (e.type == SDL_MOUSEBUTTONDOWN) {
				int mx = e.button.x / ESCALA;
				int my = e.button.y / ESCALA;

				if (e.button.button == SDL_BUTTON_LEFT) {
					segurando = true;
				} else if (e.button.button == SDL_BUTTON_RIGHT &&
					   (j.estado == PRONTO ||
					    j.estado == JOGANDO) &&
					   na_grade(&j, mx, my, &x, &y)) {
					board_toggle_flag(&j.b, x, y);
				}
			} else if (e.type == SDL_MOUSEBUTTONUP &&
				   e.button.button == SDL_BUTTON_LEFT &&
				   segurando) {
				/* a acao acontece ao soltar o botao */
				int mx = e.button.x / ESCALA;
				int my = e.button.y / ESCALA;

				segurando = false;
				if (no_rosto(&j, mx, my))
					novo_jogo(&j);
				else if ((j.estado == PRONTO ||
					  j.estado == JOGANDO) &&
					 na_grade(&j, mx, my, &x, &y))
					abrir(&j, x, y);
			}
		}

		if (j.estado == JOGANDO)
			j.tempo = (SDL_GetTicks() - j.inicio) / 1000 + 1;

		int mx, my;

		SDL_GetMouseState(&mx, &my);
		desenhar(&j, segurando, mx / ESCALA, my / ESCALA);
		SDL_Delay(16);
	}

	hashmap_destroy(j.b.celulas);
	arena_destroy(j.arena);
	SDL_DestroyRenderer(ren);
	SDL_DestroyWindow(win);
	SDL_Quit();
	return 0;
}
