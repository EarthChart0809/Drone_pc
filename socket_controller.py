import pygame
import socket
import time
import json

pygame.init()

# コントローラーの初期化
if pygame.joystick.get_count() == 0:
  print("コントローラーが接続されていません")
  exit()

j = pygame.joystick.Joystick(0)
j.init()
print(f"コントローラー接続: {j.get_name()}")

ip_address = '192.168.3.11'  # サーバー（ESP32のIPアドレス）
port = 5000  # ポート番号
buffer_size = 4092  # 一度に受け取るデータの大きさを指定

# クライアント用インスタンスを生成
client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)

try:
  # サーバーに接続を要求する（IPアドレスとポート番号を指定）
  client.connect((ip_address, port))
  print(f"サーバー {ip_address}:{port} に接続しました")
  print("コントローラーの入力を送信開始（ESCキーまたはPSボタンで終了）")
except ConnectionRefusedError:
  print("サーバーに接続できませんでした")
  exit()

def send_controller_data(data):
  """コントローラーデータをソケット通信で送信"""
  try:
    message = json.dumps(data) + "\n"
    client.sendall(bytes(message, encoding='UTF-8'))
    print(f"送信: {data}")
  except Exception as e:
    print(f"送信エラー: {e}")
    return False
  return True

try:
  running = True
  while running:
    events = pygame.event.get()
    for event in events:
      if event.type == pygame.QUIT:
        running = False
      elif event.type == pygame.JOYBUTTONDOWN:
        button_data = {"type": "button",
                       "button": event.button, "state": "pressed"}

        if event.button == 0:  # 四角ボタン
          button_data["name"] = "square"
        elif event.button == 1:  # バツボタン
          button_data["name"] = "cross"
        elif event.button == 2:  # 丸ボタン
          button_data["name"] = "circle"
        elif event.button == 3:  # 三角ボタン
          button_data["name"] = "triangle"
        elif event.button == 4:  # L1
          button_data["name"] = "L1"
        elif event.button == 5:  # R1
          button_data["name"] = "R1"
        elif event.button == 6:  # L2
          button_data["name"] = "L2"
        elif event.button == 7:  # R2
          button_data["name"] = "R2"
        elif event.button == 8:  # シェア
          button_data["name"] = "share"
        elif event.button == 9:  # オプション
          button_data["name"] = "options"
        elif event.button == 10:  # 左スティック押し込み
          button_data["name"] = "left_stick"
        elif event.button == 11:  # 右スティック押し込み
          button_data["name"] = "right_stick"
        elif event.button == 12:  # PSボタン
          button_data["name"] = "ps"
          running = False  # PSボタンで終了
        elif event.button == 13:  # タッチパッド
          button_data["name"] = "touchpad"

        if not send_controller_data(button_data):
          running = False

      elif event.type == pygame.JOYBUTTONUP:
        button_data = {"type": "button",
                       "button": event.button, "state": "released"}
        if not send_controller_data(button_data):
          running = False

      elif event.type == pygame.JOYHATMOTION:
        hat_data = {
            "type": "hat",
            "hat": event.hat,
            "value": event.value,
            "x": event.value[0],
            "y": event.value[1]
        }
        if not send_controller_data(hat_data):
          running = False

      elif event.type == pygame.JOYAXISMOTION:
        # スティックの動きが一定以上の場合のみ送信
        if abs(event.value) >= 0.1:
          axis_data = {
              "type": "axis",
              "axis": event.axis,
              "value": round(event.value, 3)
          }

          # 軸の名前を追加
          if event.axis == 0:
            axis_data["name"] = "left_stick_x"
          elif event.axis == 1:
            axis_data["name"] = "left_stick_y"
          elif event.axis == 2:
            axis_data["name"] = "right_stick_x"
          elif event.axis == 3:
            axis_data["name"] = "right_stick_y"
          elif event.axis == 4:
            axis_data["name"] = "R2_trigger"
          elif event.axis == 5:
            axis_data["name"] = "L2_trigger"

          if not send_controller_data(axis_data):
            running = False

    # キーボードのESCキーチェック
    keys = pygame.key.get_pressed()
    if keys[pygame.K_ESCAPE]:
      running = False

    time.sleep(0.01)  # CPUの負荷を軽減

except KeyboardInterrupt:
  print("\nプログラムを強制終了します")
finally:
  # 通信を終了
  try:
    end_data = {"type": "system", "message": "disconnect"}
    send_controller_data(end_data)
    client.close()
  except:
    pass
  pygame.quit()
  print("ソケット通信を終了しました")
