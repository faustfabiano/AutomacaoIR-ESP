#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <ir_LG.h> // Inclui os controles específicos para LG

// Substitua pelos seus dados de Wi-Fi
const char* ssid = "F_Router";    
const char* password = "1292324100";    
const int irPin = 4; // Defina o pino GPIO4 para o emissor IR

// Instancias de classes
WiFiClient espClient;
PubSubClient client(espClient);

// Instância do ar-condicionado LG
IRLgAc ac(irPin); 

// Estado configurado pela placa, retornado ao app durante a validacao.
bool estadoLigado = false;
int estadoTemperatura = 22;
const char* estadoModo = "ar";
const char* estadoVelocidade = "auto";

// Dados do servidor MQTT
const char* mqtt_server = "192.168.0.250"; 
const int mqtt_port = 1883;
const char* topic_publish = "fe6464c65c674037a8fea7aa34150954/app";
// Mantenha o identificador alinhado ao sufixo de topic_subscriber.
const char* placaId = "hard_1";
const char* topic_subscriber = "fe6464c65c674037a8fea7aa341509541/hard_1";

const int LED_PIN = LED_BUILTIN; 

// Pisca o LED por 100ms 
void piscarLed() {
   digitalWrite(LED_PIN, LOW); // Acende 
   delay(100); 
   digitalWrite(LED_PIN, HIGH); // Apaga 
}

// ==========================================
// FUNÇÕES DE COMANDO COM IRremoteESP8266
// ==========================================

void handleValidaPlacaOnline() {
  char estado[80];
  snprintf(estado, sizeof(estado), "ESTADO|%s|%s|%d|%s|%s",
           placaId,
           estadoLigado ? "ligado" : "desligado",
           estadoTemperatura,
           estadoModo,
           estadoVelocidade);
  client.publish(topic_publish, estado);
}

// Função centralizada para enviar o estado do Ar e publicar no MQTT
void enviaEstadoAc(String mensagem) {
  ac.send(); // Constrói o código com as definições atuais e envia
  String resposta = String(placaId) + "|" + mensagem;
  client.publish(topic_publish, resposta.c_str());
}

void handleLigaAr() {
  estadoLigado = true;
  ac.on();
  ac.setLight(false); // Apaga o display do ar condicionado
  enviaEstadoAc("Ar ligado!");
}
void handleDesligaAr() {
  estadoLigado = false;
  ac.off();
  enviaEstadoAc("Ar desligado!");
}
void handleTemp18() { estadoTemperatura = 18; ac.setTemp(18); enviaEstadoAc("Temperatura 18 graus!"); }
void handleTemp19() { estadoTemperatura = 19; ac.setTemp(19); enviaEstadoAc("Temperatura 19 graus!"); }
void handleTemp20() { estadoTemperatura = 20; ac.setTemp(20); enviaEstadoAc("Temperatura 20 graus!"); }
void handleTemp21() { estadoTemperatura = 21; ac.setTemp(21); enviaEstadoAc("Temperatura 21 graus!"); }
void handleTemp22() { estadoTemperatura = 22; ac.setTemp(22); enviaEstadoAc("Temperatura 22 graus!"); }
void handleTemp23() { estadoTemperatura = 23; ac.setTemp(23); enviaEstadoAc("Temperatura 23 graus!"); }
void handleTemp24() { estadoTemperatura = 24; ac.setTemp(24); enviaEstadoAc("Temperatura 24 graus!"); }
void handleTemp25() { estadoTemperatura = 25; ac.setTemp(25); enviaEstadoAc("Temperatura 25 graus!"); }
void handleTemp26() { estadoTemperatura = 26; ac.setTemp(26); enviaEstadoAc("Temperatura 26 graus!"); }
void handleTemp27() { estadoTemperatura = 27; ac.setTemp(27); enviaEstadoAc("Temperatura 27 graus!"); }

void handleDesligaLed() {
  ac.setLight(false); // Apaga o display do ar condicionado
  enviaEstadoAc("LED do ar desligado!");
}
void handleVelocidade1() {
  estadoVelocidade = "1";
  ac.setFan(kLgAcFanLow);
  enviaEstadoAc("Velocidade Baixa!");
}
void handleVelocidade2() {
  estadoVelocidade = "2";
  ac.setFan(kLgAcFanMedium); // CORRIGIDO: kLgAcFanMedium (escrito por extenso)
  enviaEstadoAc("Velocidade Media!");
}
void handleVelocidade3() {
  estadoVelocidade = "3";
  ac.setFan(kLgAcFanHigh);
  enviaEstadoAc("Velocidade Alta!");
}
void handleVelocidadeAuto() {
  estadoVelocidade = "auto";
  ac.setFan(kLgAcFanAuto);
  enviaEstadoAc("Velocidade Automatica!");
}
void handleModoVentilador() {
  estadoModo = "ventilador";
  ac.setMode(kLgAcFan);
  enviaEstadoAc("Modo apenas Ventilador!");
}
void handleModoAr() {
  estadoModo = "ar";
  ac.setMode(kLgAcCool);
  enviaEstadoAc("Modo Ar Condicionado (Frio)!");
}

// ==========================================

// Tabela de comandos
struct Command {
  const char* name;
  void (*action)();
};

Command commands[] = {
  {"ValidaPlacaOnline", handleValidaPlacaOnline},
  {"ar-on", handleLigaAr},
  {"ar-off", handleDesligaAr},
  {"temp-18", handleTemp18},
  {"temp-19", handleTemp19},
  {"temp-20", handleTemp20},
  {"temp-21", handleTemp21},
  {"temp-22", handleTemp22},
  {"temp-23", handleTemp23},
  {"temp-24", handleTemp24},
  {"temp-25", handleTemp25},
  {"temp-26", handleTemp26},
  {"temp-27", handleTemp27},
  {"desliga_led", handleDesligaLed},
  {"velocidade_1", handleVelocidade1},
  {"velocidade_2", handleVelocidade2},
  {"velocidade_3", handleVelocidade3},
  {"velocidade_auto", handleVelocidadeAuto},
  {"modo-ventilador", handleModoVentilador},
  {"modo-ar", handleModoAr},
  {nullptr, nullptr} // Finalizador
};

void callback(char* topic, byte* payload, unsigned int length) {
  piscarLed();

  char mensagem[length + 1];
  for (unsigned int i = 0; i < length; i++) {
    mensagem[i] = (char)payload[i];
  }
  mensagem[length] = '\0';

  Serial.println(" Mensagem Recebida: ");
  Serial.println(mensagem);

  for (int i = 0; commands[i].name != nullptr; i++) {
    if (strcmp(mensagem, commands[i].name) == 0) {
      commands[i].action(); 
      return;
    }
  }

  String resposta = String(placaId) + "|Comando não reconhecido.";
  client.publish(topic_publish, resposta.c_str());
}

void setup_wifi() {
  Serial.begin(115200);
  delay(10);
  Serial.println("\nConectando ao Wi-Fi");
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.println("\nConectado ao Wi-Fi. IP: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Tentando conectar ao MQTT...");
    char clientId[40];
    snprintf(clientId, sizeof(clientId), "ESP8266_ArLG_%s", placaId);
    if (client.connect(clientId)) {
      Serial.println("Conectado!");
      client.subscribe(topic_subscriber);
    } else {
      Serial.print("Falhou, rc=");
      Serial.print(client.state());
      Serial.println(" tentando novamente em 5s");
      delay(5000);
    }
  }
}

void setup() {
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH); // Apagado por padrão

  setup_wifi();
  
  // Inicia e configura valores iniciais pro "Ar Virtual" do ESP8266
  estadoTemperatura = 24;
  estadoLigado = false;
  estadoVelocidade = "auto";
  estadoModo = "ar";

  ac.begin();
  ac.setModel(lg_ac_remote_model_t::AKB74955603); // Define o modelo do controle remoto do ar condicionado
  ac.off();                   // Começa desligado
  ac.setFan(kLgAcFanAuto);    // Ventilação em Auto
  ac.setMode(kLgAcCool);      // Modo Frio
  ac.setTemp(estadoTemperatura);             // Temperatura padrão 22
  ac.setLight(false);          // Display LED ligado por padrão

  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  delay(50); 
}