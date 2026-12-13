#include <LiquidCrystal.h>
LiquidCrystal lcd(A0, A1, A2, A3, A4, A5);   //RS, E, D4, D5, D6, D7
//ligacao do LCD: RS = A0, E = A1, D4 = A2, D5 = A3, D6 = A4, D7 = A5

//PINOS
//LEDs que representam as cargas
const int led1 = 2;
const int led2 = 3;
const int led3 = 4;
const int led4 = 5;

//chaves que solicitam o acionamento das cargas (INPUT_PULLUP, por padrão fica HIGH, caso acionada fica LOW)
const int chave1 = 6;
const int chave2 = 7;
const int chave3 = 8;
const int chave4 = 9;

//chaves que programam a potencia maxima (bit 0, bit 1 e bit 2)
const int potBit0 = 10;
const int potBit1 = 11;
const int potBit2 = 12;

//som
const int buzzer = 13;

//CARGAS
const int P1 = 100;   //potencia da carga 1 em W (prioridade 4 - menor)
const int P2 = 200;   //potencia da carga 2 em W (prioridade 3)
const int P3 = 300;   //potencia da carga 3 em W (prioridade 2)
const int P4 = 400;   //potencia da carga 4 em W (prioridade 1 - maior)

const int TEMPO_ENTRE_ACIONAMENTOS = 1000;  //ms entre ligar uma carga e a proxima
const int PERIODO_LCD = 200;                //ms entre atualizacoes do LCD

//VARIAVEIS QUEM MANTEM VALOR FORA DO LOOP
int ligada1 = 0, ligada2 = 0, ligada3 = 0, ligada4 = 0;
//1 = LED aceso, 0 = LED apagado

int negadaAnt1 = 0, negadaAnt2 = 0, negadaAnt3 = 0, negadaAnt4 = 0;
//guarda se a carga estava negada no ciclo anterior

int cortou = 0;   //1 = uma carga ligada foi desligada por prioridade

unsigned long tUltimoAcionamento = 0;  //millis() precisa de unsigned long (int estoura em ~32 s)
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

  lcd.begin(16, 2);
  lcd.clear();
  lcd.print("Gerenc. Cargas");
  delay(1500);
  lcd.clear();
}

void loop() {
  //identificar as cargas solicitadas pelo usuario (chave fechada = LOW)
  int chaveUmAcionada = (digitalRead(chave1) == LOW);
  int chaveDoisAcionada = (digitalRead(chave2) == LOW);
  int chaveTresAcionada = (digitalRead(chave3) == LOW);
  int chaveQuatroAcionada = (digitalRead(chave4) == LOW);

  //ler a potencia maxima programada nas 3 chaves
  int potMax = lerPotenciaMaxima();
  
  int permitida1 = 0, permitida2 = 0, permitida3 = 0, permitida4 = 0;//potencia valida
  int negada1 = 0, negada2 = 0, negada3 = 0, negada4 = 0;//potencia invalida
  int soma = 0;//potencia acumulada das cargas permitidas

  if (chaveQuatroAcionada == 1) {
    if ((soma + P4) <= potMax) {
      permitida4 = 1;
      soma = soma + P4;
    } else {
      negada4 = 1;
    }
  }

    if (chaveTresAcionada == 1) {
    if ((soma + P3) <= potMax) {
      permitida3 = 1;
      soma = soma + P3;
    } else {
      negada3 = 1;
    }
  }

  if (chaveDoisAcionada == 1) {
    if ((soma + P2) <= potMax) {
      permitida2 = 1;
      soma = soma + P2;
    } else {
      negada2 = 1;
    }
  }

  if (chaveUmAcionada == 1) {
    if ((soma + P1) <= potMax) {
      permitida1 = 1;
      soma = soma + P1;
    } else {
      negada1 = 1;
    }
  }

  //0 = OK, 1 = sobrecarga, 2 = desligamento por prioridade
  int status = 0;

  if (negada1 == 1 || negada2 == 1 || negada3 == 1 || negada4 == 1) {
    status = 1;
  }

  if (soma > 0 &&
      ((negada1 == 1 && ligada1 == 1) || (negada2 == 1 && ligada2 == 1) ||
      (negada3 == 1 && ligada3 == 1) || (negada4 == 1 && ligada4 == 1))) {
    status = 2;
  }

  if (status == 0) {
    cortou = 0;
  }

  if (status == 2) {
    cortou = 1; //porque o status 2 fica pouquissimo tempo já que tá no loop
  }             //cortou como tá fora, se mantem 1 até que o status volte a 0

  //produz o som mostrando que deu desligamento por prioridade/sobrecarga
  if ((negada1 == 1 && negadaAnt1 == 0) || (negada2 == 1 && negadaAnt2 == 0) ||
      (negada3 == 1 && negadaAnt3 == 0) || (negada4 == 1 && negadaAnt4 == 0)) {
    tone(buzzer, 1000, 1000);
  }

  negadaAnt1 = negada1;
  negadaAnt2 = negada2;
  negadaAnt3 = negada3;
  negadaAnt4 = negada4;

  //desligar imediatamente toda carga que nao eh mais permitida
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

  //ligar as cargas permitidas, UMA por vez, respeitando a temporizacao.
  //a de maior prioridade eh ligada primeiro.
  if (millis() - tUltimoAcionamento >= TEMPO_ENTRE_ACIONAMENTOS) {

    /*se fosse 4 ifs separados, todos os que fossem ligados iam acender de uma vez
    mas como tem o else if, apenas um deles é feito por loop, e devido a logico do if anterior 
    + atribuicao de millis a tUltimoAcionamento, é só feita uma operação a cada segundo*/
    if (ligada4 == 0 && permitida4 == 1) {
      ligada4 = 1;
      digitalWrite(led4, HIGH);
      tUltimoAcionamento = millis();
    } else if (ligada3 == 0 && permitida3 == 1) {
      ligada3 = 1;
      digitalWrite(led3, HIGH);
      tUltimoAcionamento = millis();
    } else if (ligada2 == 0 && permitida2 == 1) {
      ligada2 = 1;
      digitalWrite(led2, HIGH);
      tUltimoAcionamento = millis();
    } else if (ligada1 == 0 && permitida1 == 1) {
      ligada1 = 1;
      digitalWrite(led1, HIGH);
      tUltimoAcionamento = millis();
    }
  }

  //calcular a potencia realmente em uso e a quantidade de cargas ligadas
  int potUsada = 0;
  int qtd = 0;
  if (ligada1 == 1) { potUsada = potUsada + P1; qtd++; }
  if (ligada2 == 1) { potUsada = potUsada + P2; qtd++; }
  if (ligada3 == 1) { potUsada = potUsada + P3; qtd++; }
  if (ligada4 == 1) { potUsada = potUsada + P4; qtd++; }

  //atualizar o LCD a cada PERIODO_LCD
  if (millis() - tLcd >= PERIODO_LCD) {
    tLcd = millis();

    //linha 0: potencia maxima e potencia usada
    lcd.setCursor(0, 0);
    lcd.print("Pm:");
    lcd.print(potMax);
    lcd.print("W Pu:");
    lcd.print(potUsada);  
    lcd.print("W        ");

    //linha 1: quantidade de cargas e situacao
    lcd.setCursor(0, 1);
    lcd.print("Cg:");
    lcd.print(qtd);
    lcd.print(" ");
    if (status == 0) {
      lcd.print("OK.        ");
    } else if (cortou == 1) { 
      lcd.print("DESL.PRIOR.");//quando o limite confortava as cargas, mas depois abaixou o limite, tava 600W -> 600W, depois diminuiu o limite pra 500W
    } else {
      lcd.print("SOBRECARGA ");//quando as cargas estão maiores que o limite, 500W carga e foi ligado 600 W de carga.
    }
  }
}

//le as 3 chaves e devolve a potencia maxima em W:
//000 = 200 W, 001 = 300 W, ... 111 = 900 W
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