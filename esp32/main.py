# Historical MicroPython source: ESP32/main004.py (sanitized).
try:
  import usocket as socket
except:
  import socket

import network,urequests
from machine import I2C,Pin
import machine,math,time,esp
esp.osdebug(None)

import gc
gc.collect()

ssid = "YOUR_WIFI_SSID"
password = "YOUR_WIFI_PASSWORD"
ifttt_key = ""  # Empty by default: do not send cloud notifications.

station = network.WLAN(network.STA_IF)

station.active(True)
station.connect(ssid, password)

while station.isconnected() == False:
  pass
s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
s.bind(('', 80))
s.listen(5)

class accel():
    def __init__(self, i2c, addr=0x68):
        self.iic = i2c
        self.addr = addr
        self.iic.start()
        self.iic.writeto(self.addr, bytearray([107, 0]))
        self.iic.stop()

    def get_raw_values(self):
        self.iic.start()
        a = self.iic.readfrom_mem(self.addr, 0x3B, 14)
        self.iic.stop()
        return a

    def get_ints(self):
        b = self.get_raw_values()
        c = []
        for i in b:
            c.append(i)
        return c

    def bytes_toint(self, firstbyte, secondbyte):
        if not firstbyte & 0x80:
            return firstbyte << 8 | secondbyte
        return - (((firstbyte ^ 255) << 8) | (secondbyte ^ 255) + 1)

    def get_values(self):
        raw_ints = self.get_raw_values()
        vals = {}
        vals["AcX"] = self.bytes_toint(raw_ints[0], raw_ints[1])
        vals["AcY"] = self.bytes_toint(raw_ints[2], raw_ints[3])
        vals["AcZ"] = self.bytes_toint(raw_ints[4], raw_ints[5])
        return vals
    def get_angle(self):
        angs={}
        angs['AnX']=math.acos((self.get_values()['AcX']-1200)/32767.0)*57.29577
        angs['AnY']=math.acos((self.get_values()['AcY']-200)/32767.0)*57.29577
        angs['AnZ']=math.acos((self.get_values()['AcZ']+5800)/32767.0)*57.29577
        return angs

def web_page():

  html = """<html><head><meta name="viewport" content="width=device-width, initial-scale=1">
  <link rel="icon" href="data:,"></head><body></body></html>"""
  return html

def ifttt(t):
    if not ifttt_key:
      return

    try:
      sensor_readings = {'value1':t}

      request_headers = {'Content-Type': 'application/json'}

      request = urequests.post(
        'https://maker.ifttt.com/trigger/ESP8266_2048/with/key/' + ifttt_key,
        json=sensor_readings,
        headers=request_headers)
      request.close()
    except OSError as e:
      t1=0

i2c = I2C(scl=Pin(22), sda=Pin(21))
mpu= accel(i2c)
origin={}
origin['AnX']=60
origin['AnY']=90
origin['AnZ']=80

send_pin = Pin(19, Pin.OUT)
msb_pin = Pin(18, Pin.OUT)
lsb_pin = Pin(5, Pin.OUT)
over_pin = Pin(34, Pin.IN)
t=0
while True:
    if over_pin.value()==0:
        t=1
        if (mpu.get_angle()['AnX']>origin['AnX']+4) and (mpu.get_angle()['AnZ']<origin['AnZ']-4):
            send_pin.value(1)
            msb_pin.value(0)
            lsb_pin.value(0)
        elif (mpu.get_angle()['AnX']>origin['AnX']+5) and (mpu.get_angle()['AnY']>origin['AnY']+5):
            send_pin.value(1)
            msb_pin.value(0)
            lsb_pin.value(1)
        elif (mpu.get_angle()['AnX']>origin['AnX']+5) and (mpu.get_angle()['AnZ']>origin['AnZ']+5):
            send_pin.value(1)
            msb_pin.value(1)
            lsb_pin.value(0)
        elif (mpu.get_angle()['AnX']>origin['AnX']+5) and (mpu.get_angle()['AnY']<origin['AnY']-5):
            send_pin.value(1)
            msb_pin.value(1)
            lsb_pin.value(1)
        else:
            send_pin.value(0)
        time.sleep_ms(600)
        send_pin.value(0)
        msb_pin.value(0)
        lsb_pin.value(0)
    elif over_pin.value()==1 and t==1:
        if station.ifconfig()[0]=='0.0.0.0':
            station.active(True)
            station.connect(ssid, password)
        t=0
        conn, addr = s.accept()
        request = conn.recv(1024)
        request = str(request)
        score = request.find('/?score=')
        if score == 6:
            a=request[14:21]
            for i in range(0,len(a)):
                if not (a[i]<='9' and a[i]>='0'):
                    l=i
                    break
            ifttt(a[:l])
        response = web_page()
        conn.send('HTTP/1.1 200 OK\n')
        conn.send('Content-Type: text/html\n')
        conn.send('Connection: close\n\n')
        conn.sendall(response)
        conn.close()
