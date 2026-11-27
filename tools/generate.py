
import json
import qrcode

payload = {
    "type": "helmet_tracker",
    "version": 1,
    "device_uid": "HG-009678AC-9700-4F4F-A0C6-C8E6C2A65F3E"
}

qr_data = json.dumps(payload)

qr = qrcode.QRCode(
    version=None,
    error_correction=qrcode.constants.ERROR_CORRECT_H,
    box_size=10,
    border=4
)

qr.add_data(qr_data)
qr.make(fit=True)

image = qr.make_image(
    fill_color="black",
    back_color="white"
)

image.save("helmguard_qr.png")

print("QR Code berhasil dibuat!")
print("Payload:")
print(json.dumps(payload, indent=4))
print("Output: helmguard_qr.png")
