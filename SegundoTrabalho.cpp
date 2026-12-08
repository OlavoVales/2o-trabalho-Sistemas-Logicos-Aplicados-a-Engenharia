#include <LiquidCrystal.h>
LiquidCrystal lcd(A0, A1, A2, A3, A4, A5);   // RS, E, D4, D5, D6, D7
// Ligação do LCD: RS = A0, E = A1, D4 = A2, D5 = A3, D6 = A4, D7 = A5

// ================= PINOS =================
// LEDs que representam as cargas
const int led1 = 2;
const int led2 = 3;
const int led3 = 4;
const int led4 = 5;

// Chaves que solicitam o acionamento das cargas (INPUT_PULLUP: chave fechada = LOW)
const int chave1 = 6;
const int chave2 = 7;
const int chave3 = 8;
const int chave4 = 9;

// Chaves que programam a potência máxima (bit 0, bit 1 e bit 2)
const int potBit0 = 10;
const int potBit1 = 11;
const int potBit2 = 12;

// Sinal sonoro
const int buzzer = 13;

// ================= PARÂMETROS DAS CARGAS =================
const int P1 = 100;   // potência da carga 1 em W 
const int P2 = 200;   // potência da carga 2 em W 
const int P3 = 300;   // potência da carga 3 em W
const int P4 = 400;   // potência da carga 4 em W 

const int TEMPO_ENTRE_ACIONAMENTOS = 1000;  // ms entre ligar uma carga e a próxima
const int PERIODO_LCD = 200;                // ms entre atualizações do LCD

// ================= VARIÁVEIS DE ESTADO =================
int ligada1 = 0, ligada2 = 0, ligada3 = 0, ligada4 = 0;
// 1 = LED aceso, 0 = LED apagado

int negadaAnt1 = 0, int negadaAnt2 = 0, int negadaAnt3 = 0, int negadaAnt4 = 0;
// guarda se a carga estava negada no ciclo anterior

unsigned long tUltimoAcionamento = 0;  // millis() precisa de unsigned long (int estoura em ~32 s)
unsigned long tLcd = 0;

void setup() {
  pinMode(led1, OUTPUT);
  pinMode(led2, OUTPUT);
  pinMode(led3, OUTPUT);
  pinMode(led4, OUTPUT);

  pinMode(chave1, INPUT_PULLUP);
  pinMode(chave2, INPUT_PULLUP);
  pinMode(chave3, INPUT_PULLUP);
  pinMode(chave4, INPUT_PULLUP);

  pinMode(potBit0, INPUT_PULLUP);
  pinMode(potBit1, INPUT_PULLUP);
  pinMode(potBit2, INPUT_PULLUP);

  pinMode(buzzer, OUTPUT);

  lcd.begin(16, 2);                  // LCD com 16 colunas e 2 linhas
  lcd.clear();
  lcd.print("Gerenc. Cargas");
  delay(1500);
  lcd.clear();
}

void loop() {
  //Identificar as cargas solicitadas pelo usuário (chave fechada = LOW)
  int chaveUmAcionada = (digitalRead(chave1) == LOW);
  int chaveDoisAcionada = (digitalRead(chave2) == LOW);
  int chaveTresAcionada = (digitalRead(chave3) == LOW);
  int chaveQuatroAcionada = (digitalRead(chave4) == LOW);

  //Ler a potência máxima programada nas 3 chaves
  int potMax = lerPotenciaMaxima();
  
  int permitida1 = 0, permitida2 = 0, permitida3 = 0, permitida4 = 0;
  int negada1 = 0, negada2 = 0, negada3 = 0, negada4 = 0;
  int soma = 0;        // potência acumulada das cargas permitidas
  int estourou = 0;    // 1 = alguma carga já não coube no limite

  if (chaveUmAcionada == 1) {
    if (estourou == 0 && (soma + P1) <= potMax) {
      permitida1 = 1;
      soma = soma + P1;
    } else {
      estourou = 1;
      negada1 = 1;
    }
  }

  if (chaveDoisAcionada == 1) {
    if (estourou == 0 && (soma + P2) <= potMax) {
      permitida2 = 1;
      soma = soma + P2;
    } else {
      estourou = 1;
      negada2 = 1;
    }
  }

  if (chaveTresAcionada == 1) {
    if (estourou == 0 && (soma + P3) <= potMax) {
      permitida3 = 1;
      soma = soma + P3;
    } else {
      estourou = 1;
      negada3 = 1;
    }
  }

  if (chaveQuatroAcionada == 1) {
    if (estourou == 0 && (soma + P4) <= potMax) {
      permitida4 = 1;
      soma = soma + P4;
    } else {
      estourou = 1;
      negada4 = 1;
    }
  }

  //Situação para o display
  //0 = OK | 1 = sobrecarga (carga impedida de ligar) | 2 = desligamento por prioridade
  int status = 0;

  if (negada1 == 1 || negada2 == 1 || negada3 == 1 || negada4 == 1) {
    status = 1;
  }

  if ((negada1 == 1 && ligada1 == 1) || (negada2 == 1 && ligada2 == 1) ||
      (negada3 == 1 && ligada3 == 1) || (negada4 == 1 && ligada4 == 1)) {
    status = 2;
  }

  //Sinal sonoro: toca quando uma solicitação passa a NÃO poder ser atendida
  if ((negada1 == 1 && negadaAnt1 == 0) || (negada2 == 1 && negadaAnt2 == 0) ||
      (negada3 == 1 && negadaAnt3 == 0) || (negada4 == 1 && negadaAnt4 == 0)) {
    tone(buzzer, 1500, 300);         // 1500 Hz durante 300 ms (não trava o programa)
  }

  negadaAnt1 = negada1;
  negadaAnt2 = negada2;
  negadaAnt3 = negada3;
  negadaAnt4 = negada4;

  //Desligar imediatamente toda carga que não é mais permitida
  if (ligada1 == 1 && permitida1 == 0) {
    ligada1 = 0;
    digitalWrite(led1, LOW);
  }

  if (ligada2 == 1 && permitida2 == 0) {
    ligada2 = 0;
    digitalWrite(led2, LOW);
  }

  if (ligada3 == 1 && permitida3 == 0) {
    ligada3 = 0;
    digitalWrite(led3, LOW);
  }

  if (ligada4 == 1 && permitida4 == 0) {
    ligada4 = 0;
    digitalWrite(led4, LOW);
  }

  //Ligar as cargas permitidas, UMA por vez, respeitando a temporização.
  //A de maior prioridade é ligada primeiro.
  if (millis() - tUltimoAcionamento >= TEMPO_ENTRE_ACIONAMENTOS) {
    if (permitida1 == 1 && ligada1 == 0) {
      ligada1 = 1;
      digitalWrite(led1, HIGH);
      tUltimoAcionamento = millis();
    } else if (permitida2 == 1 && ligada2 == 0) {
      ligada2 = 1;
      digitalWrite(led2, HIGH);
      tUltimoAcionamento = millis();
    } else if (permitida3 == 1 && ligada3 == 0) {
      ligada3 = 1;
      digitalWrite(led3, HIGH);
      tUltimoAcionamento = millis();
    } else if (permitida4 == 1 && ligada4 == 0) {
      ligada4 = 1;
      digitalWrite(led4, HIGH);
      tUltimoAcionamento = millis();
    }
  }

  //Calcular a potência realmente em uso e a quantidade de cargas ligadas
  int potUsada = 0;
  int qtd = 0;
  if (ligada1 == 1) { potUsada = potUsada + P1; qtd++; }
  if (ligada2 == 1) { potUsada = potUsada + P2; qtd++; }
  if (ligada3 == 1) { potUsada = potUsada + P3; qtd++; }
  if (ligada4 == 1) { potUsada = potUsada + P4; qtd++; }

  //Atualizar o LCD a cada PERIODO_LCD
  if (millis() - tLcd >= PERIODO_LCD) {
    tLcd = millis();

    // Linha 0: potência máxima e potência usada
    lcd.setCursor(0, 0);
    lcd.print("Pm:");
    imprimir3(potMax);
    lcd.print("W Pu:");
    imprimir3(potUsada);
    lcd.print("W ");

    // Linha 1: quantidade de cargas e situação (textos com 11 caracteres para limpar sobra)
    lcd.setCursor(0, 1);
    lcd.print("Cg:");
    lcd.print(qtd);
    lcd.print(" ");
    if (status == 0) {
      lcd.print("OK         ");
    } else if (status == 1) {
      lcd.print("SOBRECARGA ");
    } else {
      lcd.print("DESL.PRIOR.");
    }
  }
}

// Lê as 3 chaves e devolve a potência máxima em W:
// código 000 = 200 W, 001 = 300 W, ... 111 = 900 W
int lerPotenciaMaxima() {

  int codigo = 0;

  if (digitalRead(potBit0) == LOW) {
    codigo = codigo + 1;
  }

  if (digitalRead(potBit1) == LOW) {
    codigo = codigo + 2;
  }

  if (digitalRead(potBit2) == LOW) {
    codigo = codigo + 4;
  }

  return 200 + 100 * codigo;
}

// Imprime um número com 3 posições (completa com espaços à esquerda)
void imprimir3(int valor) {
  if (valor < 100) {
    lcd.print(" ");
  }
  if (valor < 10) {
    lcd.print(" ");
  }
  lcd.print(valor);
}