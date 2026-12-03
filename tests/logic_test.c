#include "logic.h"
#include <assert.h>
#include <ncursesw/ncurses.h>
#include <stdio.h>
#include <stdlib.h>

static void tick(EstadoJogo *game, int first, int second) {
  int movement = 0;
  time_t last = time(NULL);
  atualizarJogo(game, first, second, &movement, &last);
}

static EstadoJogo setup(int option) {
  EstadoJogo game = {0};
  iniciarJogo(&game, option);
  // Freeze fish movement in each test tick and avoid accidental captures.
  game.peixe.ativo = 0;
  return game;
}

static void test_modes(void) {
  for (int option = 1; option <= 9; option++) {
    EstadoJogo g = setup(option);
    assert(g.ativo == 1);
    assert(g.jogadores == (option >= 4 && option <= 6 ? 2 : 1));
    assert(g.modo == (ModoJogo)(1 + (option - 1) % 3));
    assert(g.tempo == (option >= 7 ? 9999 : g.modo == MAIS_PESO ? 45 : 60));
    assert(g.p1.peixes == 0 && g.p1.peso == 0 && g.p1.empilhados == 0);
    assert(g.p2.peixes == 0 && g.p2.peso == 0 && g.p2.empilhados == 0);
  }
}

static void test_hook(void) {
  Jogador player = {.linha = 7, .coluna = 10};
  const int expected[4][2][2] = {
    {{6, 11}, {5, 11}}, {{7, 12}, {7, 13}},
    {{8, 11}, {9, 11}}, {{7, 9}, {7, 8}}
  };
  int row, col;
  for (int d = 0; d < 4; d++) {
    player.direcao = (Direcao)d;
    for (int pos = 0; pos <= 1; pos++) {
      obterCelulaAnzol(&player, MAIS_PEIXES, pos, &row, &col);
      assert(row == expected[d][pos][0] && col == expected[d][pos][1]);
    }
    obterCelulaAnzol(&player, MAIS_PESO, -3, &row, &col);
    assert(row == expected[d][0][0] && col == expected[d][0][1]);
    obterCelulaAnzol(&player, MAIS_PESO, 5, &row, &col);
    assert(row == expected[d][1][0] && col == expected[d][1][1]);
    obterCelulaAnzol(&player, EMPILHAR, 1, &row, &col);
    assert(row == 6 && col == 10);
  }
}

static int score(const Jogador *p, ModoJogo mode) {
  return mode == MAIS_PEIXES ? p->peixes : mode == MAIS_PESO ? p->peso : p->empilhados;
}

static void test_scoring(void) {
  for (int mode = MAIS_PEIXES; mode <= EMPILHAR; mode++) {
    for (int player = 1; player <= 2; player++) {
      for (int color = 0; color <= 2; color++) {
        EstadoJogo g = setup(mode + 3);
        Jogador *catcher = player == 1 ? &g.p1 : &g.p2;
        Jogador *other = player == 1 ? &g.p2 : &g.p1;
        g.peixe.ativo = 1;
        g.peixe.cor = color;
        g.peixe.peso = 3;
        obterCelulaAnzol(catcher, g.modo, 0, &g.peixe.linha, &g.peixe.coluna);
        tick(&g, ERR, ERR);
        int expected = (mode == MAIS_PESO ? 3 : 1) + (color == player ? (mode == MAIS_PESO ? 2 : 1) : 0);
        assert(score(catcher, g.modo) == expected);
        assert(score(other, g.modo) == 0);
        assert(g.animacaoPontos == expected && g.animacaoJogador == player);
        assert(g.tocarSomCaptura == 1);
      }
    }
  }
}

static void test_boundaries_and_collision(void) {
  EstadoJogo g = setup(4);
  g.p1.linha = 6; g.p1.coluna = 10; g.p1.direcao = DIRECAO_CIMA;
  g.p2.linha = 6; g.p2.coluna = 12; g.p2.direcao = DIRECAO_CIMA;
  tick(&g, 'd', ERR);
  assert(g.p1.coluna == 10);
  tick(&g, ERR, KEY_LEFT);
  assert(g.p2.coluna == 12);
  tick(&g, 'w', ERR);
  assert(g.p1.linha == 5);
  g.p1.linha = 2; g.p1.coluna = 10; g.p1.direcao = DIRECAO_CIMA;
  tick(&g, 'W', ERR);
  assert(g.p1.linha == 2);
  g.p1.linha = 1; g.p1.coluna = 10; g.p1.direcao = DIRECAO_DIREITA;
  tick(&g, 'z', ERR);
  assert(g.p1.direcao == DIRECAO_DIREITA);
  tick(&g, 'X', ERR);
  assert(g.p1.direcao == DIRECAO_BAIXO);
}

static void test_clock(void) {
  EstadoJogo timed = setup(1), practice = setup(7);
  int movement = 0;
  time_t last = time(NULL) - 2;
  atualizarJogo(&timed, ERR, ERR, &movement, &last);
  assert(timed.tempo == 59);
  last = time(NULL) - 2;
  atualizarJogo(&practice, ERR, ERR, &movement, &last);
  assert(practice.tempo == 9999);
}

int main(void) {
  srand(42);
  test_modes();
  test_hook();
  test_scoring();
  test_boundaries_and_collision();
  test_clock();
  puts("Penguin Fishing logic checks passed.");
  return 0;
}
