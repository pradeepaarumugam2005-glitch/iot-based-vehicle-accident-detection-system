import serial
import time
from twilio.rest import Client

SERIAL_PORT = "COM3"       # your serial port
BAUDRATE = 115200

account_sid = "ENTER YOUR TWILIO ID"
auth_token  = "ENTER YOUR TWILIO TOKEN"
TWILIO_FROM = "TWILIO NUM"  # Twilio number
TO_NUMBER   = "ENTER NUM TO SEND MESSAGE"    # your number

client = Client(account_sid, auth_token)

alert_sent = False   # one-time lock

def send_sms(body):
    try:
        print("Connecting to Twilio API...")
        message = client.messages.create(
            body=body,
            from_=TWILIO_FROM,
            to=TO_NUMBER
        )
        print("Twilio SID:", message.sid)
    except Exception as e:
        print("Twilio send error:", e)

def main():
    global alert_sent
    print("Opening serial", SERIAL_PORT)
    ser = serial.Serial(SERIAL_PORT, BAUDRATE, timeout=2)
    time.sleep(2)

    print("Listening for ALERT lines...")

    while True:
        try:
            line = ser.readline().decode(errors='ignore').strip()
            if not line:
                continue

            print("RX >", line)

            # Only first time SMS
            if "ACCIDENT DETECTED" in line and not alert_sent:
                try:
                    parts = line.split(',')
                    lat = parts[1].split(':')[1].strip()
                    lon = parts[2].split(':')[1].strip()

                    maps_link = f"http://maps.google.com/?q={lat}+{lon}"
                    body = f" ACCIDENT ALERT!\nLocation: {lat}, {lon}\nMap: {maps_link}"

                    
                    send_sms(body)

                    alert_sent = True   # lock after first SMS
                    print("Sending SMS:", body)

                except Exception as e:
                    print("Parsing error:", e)

        except KeyboardInterrupt:
            print("Exiting.")
            break
        except Exception as e:
            print("Error reading serial:", e)
            time.sleep(1)

if __name__ == "__main__":
    main()
