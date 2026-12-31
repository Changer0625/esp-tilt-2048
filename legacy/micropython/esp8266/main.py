# Historical MicroPython source: ESP8266/main013.py (sanitized).
from machine import Pin, I2C
import ssd1306
import time,network,urequests
s=0
oled = ssd1306.SSD1306_I2C(128, 64, I2C(scl=Pin(5), sda=Pin(4)))
block=[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0]
sp = Pin(14, Pin.IN)
mp = Pin(12, Pin.IN)
lp = Pin(13, Pin.IN)
op = Pin(0, Pin.OUT)


def display():
    oled.invert(True)
    for i in range(0,16):
        x=int(i/4)*16+4
        y=int(i%4)*32
        oled.text(str(block[i]), y, x)
    oled.show()
def up():
    global s
    for i in range(0,3):
        for j in range(0,12):
            if block[j]==0:
                block[j]=block[j+4]
                block[j+4]=0
    for i in range(0,12):
        if block[i]==block[i+4]:
            block[i]=block[i]*2
            s+=block[i]
            block[i+4]=0
    for i in range(0,12):
            if block[i]==0:
                block[i]=block[i+4]
                block[i+4]=0

def down():
    global s
    for i in range(0,3):
        for j in range(15,3,-1):
            if block[j]==0:
                block[j]=block[j-4]
                block[j-4]=0
    for i in range(15,3,-1):
        if block[i]==block[i-4]:
            block[i]=block[i]*2
            s+=block[i]
            block[i-4]=0
    for i in range(15,3,-1):
            if block[i]==0:
                block[i]=block[i-4]
                block[i-4]=0

def left():
    global s
    for i in range(0,3):
        for j in range(0,4):
            for k in range(0+j*4,3+j*4):
                if block[k]==0:
                    block[k]=block[k+1]
                    block[k+1]=0
    for i in range(0,4):
        for j in range(0+i*4,3+i*4):
            if block[j]==block[j+1]:
                block[j]=block[j]*2
                s+=block[j]
                block[j+1]=0
    for i in range(0,4):
            for j in range(0+i*4,3+i*4):
                if block[j]==0:
                    block[j]=block[j+1]
                    block[j+1]=0


def right():
    global s
    for i in range(0,3):
        for j in range(0,4):
            for k in range(3+4*j,0+4*j,-1):
                if block[k]==0:
                    block[k]=block[k-1]
                    block[k-1]=0
    for i in range(0,4):
        for j in range(3+i*4,0+i*4,-1):
            if block[j]==block[j-1]:
                block[j]=block[j]*2
                s+=block[j]
                block[j-1]=0
    for i in range(0,4):
            for j in range(3+4*i,0+4*i,-1):
                if block[j]==0:
                    block[j]=block[j-1]
                    block[j-1]=0

def add_block():
    random_time = time.localtime()[5]
    zero=[]
    list_is_null=1
    for i in range(0,16):
        if block[i]==0:
            zero.append(i)
            list_is_null=0
    if list_is_null==0:
        two_or_four=(random_time%2)*2+2
        block[zero[random_time%len(zero)]]=two_or_four

def over():
    full=1
    different=1
    for i in range(0,len(block)):
        if block[i]==0:
            full=0
    if full==1:
        for i in range(0,4):
            for j in range(0,3):
                if block[j+i*4]==block[j+i*4+1]:
                    different=0
        for i in range(0,12):
            if block[i]==block[i+4]:
                different=0
    if full==1 and different==1:
        op.value(1)
        time.sleep_ms(250)
        send_score()
        op.value(0)
        up_flag=0
        while(1):
            oled.fill(0)
            oled.invert(False)
            oled.text('GAME OVER!', 24, 4)
            oled.text('Score:'+str(s), 0, 20)
            oled.text('UpTwicePlayAgain', 0, 36)
            oled.text('Up Times:'+str(up_flag), 24, 52)
            oled.show()
            if flag()=='w':
                up_flag+=1
            if up_flag>=2:
                start()
            time.sleep_ms(500)

def start():
    global s,block
    op.value(0)
    s=0
    down_flag=0
    block=[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0]
    while(1):
        oled.fill(0)
        oled.invert(False)
        oled.text('Welcome to 2048!', 0, 4)
        oled.text('DownTwiceToStart', 0, 20)
        oled.text('Down Times:'+str(down_flag), 8, 36)
        oled.text('Made by Changer', 0, 52)
        oled.show()
        if flag()=='s':
            down_flag+=1
        if down_flag>=2:
            main()
        time.sleep_ms(500)
def net():
    station = network.WLAN(network.STA_IF)
    station.active(True)
    station.connect("YOUR_WIFI_SSID", "YOUR_WIFI_PASSWORD")
    connected=False
    while True:
        if not station.ifconfig()[0] == '0.0.0.0':
            connected=True
        if connected:
            start()
        else:
            oled.fill(0)
            oled.invert(False)
            oled.text('Welcome to 2048!', 0, 4)
            oled.text('ConnectYourPhone', 0, 20)
            oled.text('Please Wait', 20, 36)
            oled.text('Made by Changer', 0, 52)
            oled.show()

def send_score():
    global s
    response = urequests.get('http://192.0.2.10/?score='+str(s))

def flag():
    if sp.value()==1 and mp.value()==0 and lp.value()==0:
        return 'w'
    elif sp.value()==1 and mp.value()==0 and lp.value()==1:
        return 'a'
    elif sp.value()==1 and mp.value()==1 and lp.value()==0:
        return 's'
    elif sp.value()==1 and mp.value()==1 and lp.value()==1:
        return 'd'
def main():
    oled.fill(0)
    add_block()
    display()
    time.sleep_ms(500)
    while(1):
        if flag()=='w':
            oled.fill(0)
            up()
            add_block()
        elif flag()=='s':
            oled.fill(0)
            down()
            add_block()
        elif flag()=='a':
            oled.fill(0)
            left()
            add_block()
        elif flag()=='d':
            oled.fill(0)
            right()
            add_block()
        display()
        over()
        time.sleep_ms(500)


net()
