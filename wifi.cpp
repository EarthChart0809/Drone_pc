//#ESP32-PC間通信用プログラム(ESP32側)
//ライブラリのインクルード
#include <WiFi.h>
#include <ArduinoJson.h>
const char* ssid     = "7C131D400B09-2G";//適宜ネットワークのSSIDに書き換えてください
const char* password = "2d2erggsepr325";//適宜ネットワークのパスワードに書き換えてください
WiFiServer server(5000);//ポート番号5000でサーバーとして使用する
String message;
String oneLetter;

// コントローラーデータを処理する関数
void processControllerData(String jsonData) {
  DynamicJsonDocument doc(1024);
  DeserializationError error = deserializeJson(doc, jsonData);
  
  if (error) {
    Serial.print("JSON解析エラー: ");
    Serial.println(error.c_str());
    return;
  }
  
  String type = doc["type"];
  
  if (type == "button") {
    String buttonName = doc["name"];
    String state = doc["state"];
    int buttonNum = doc["button"];
    
    Serial.printf("ボタン: %s (%d) - %s\n", buttonName.c_str(), buttonNum, state.c_str());
    
    // ボタンごとの処理
    if (buttonName == "square" && state == "pressed") {
      Serial.println("→ 四角ボタンが押されました");
    } else if (buttonName == "cross" && state == "pressed") {
      Serial.println("→ バツボタンが押されました");
    } else if (buttonName == "circle" && state == "pressed") {
      Serial.println("→ 丸ボタンが押されました");
    } else if (buttonName == "triangle" && state == "pressed") {
      Serial.println("→ 三角ボタンが押されました");
    }
    
  } else if (type == "axis") {
    String axisName = doc["name"];
    float value = doc["value"];
    int axisNum = doc["axis"];
    
    Serial.printf("軸: %s (%d) - 値: %.3f\n", axisName.c_str(), axisNum, value);
    
    // スティックの処理例
    if (axisName == "left_stick_x") {
      Serial.printf("→ 左スティックX: %.3f\n", value);
    } else if (axisName == "left_stick_y") {
      Serial.printf("→ 左スティックY: %.3f\n", value);
    }
    
  } else if (type == "hat") {
    int x = doc["x"];
    int y = doc["y"];
    
    Serial.printf("十字キー: X=%d, Y=%d\n", x, y);
    
    // 十字キーの方向判定
    if (x == 1 && y == 0) Serial.println("→ 右");
    else if (x == -1 && y == 0) Serial.println("→ 左");
    else if (x == 0 && y == 1) Serial.println("→ 上");
    else if (x == 0 && y == -1) Serial.println("→ 下");
    else if (x == 0 && y == 0) Serial.println("→ 中央");
    
  } else if (type == "system") {
    String msg = doc["message"];
    if (msg == "disconnect") {
      Serial.println("クライアントが切断要求を送信しました");
    }
  }
}
void setup()
{
    Serial.begin(115200);//ビットレート115200でシリアル通信を開始
    Serial.println();
    Serial.println();
    Serial.print("Connecting to ");
    Serial.println(ssid);
    WiFi.begin(ssid, password);//アクセスポイントに接続
    while (WiFi.status() != WL_CONNECTED) {//接続が完了しない場合"・"を打って待機
        delay(500);
        Serial.print(".");
    }
    
//接続が完了したら以下の内容を表示
    Serial.println("");
    Serial.println("WiFi connected.");
    Serial.println("IP address: ");
    Serial.println(WiFi.localIP());//自身のIPアドレスを表示
    
    server.begin();//サーバー開始
}
int value = 0;
unsigned long lastIpDisplay = 0; // 最後にIPアドレスを表示した時刻
const unsigned long ipDisplayInterval = 5000; // 5秒間隔

void loop(){
    // 定期的にIPアドレスを表示
    unsigned long currentTime = millis();
    if (currentTime - lastIpDisplay >= ipDisplayInterval) {
        Serial.print("Current IP address: ");
        Serial.println(WiFi.localIP());
        lastIpDisplay = currentTime;
    }
    
    WiFiClient client = server.available();//サーバーに接続され、読み取り可能なデータがあるクライアントを取得
    if (client) {//クライアントの情報が取得出来た場合（クライアントに対しサーバーが開かれている場合）
        Serial.println("New Client Connected.");
        String currentLine = "";//クライアントから得たデータを格納するための文字列を用意
        
        while (client.connected()) {            // client.connected()は接続時True,切断時Falth
            if (client.available()) {             // client.available()は読み込み可能なバイト数を返す
                char c = client.read();  //クライアントから送信されたデータを1バイトだけ読み取る
                
                if (c == '\n') {                    // 読み取った文字が改行コード(/n)だった場合
                    if (currentLine.length() > 0) {
                        Serial.println("受信データ: " + currentLine);
                        
                        // JSONデータを処理
                        processControllerData(currentLine);
                        
                        // クライアントに応答を送信
                        message = "OK";
                        client.print(message);
                        
                        currentLine = ""; // バッファをクリア
                    }
                } else if (c != '\r') {  // 受け取った文字が改行コードではない場合
                    currentLine += c;      //変数currentLineに受け取った文字を追加する
                }
            }
            
            // 短い待機でCPU負荷を軽減
            delay(1);
        }
        
        Serial.println("Client Disconnected.");
    }
}