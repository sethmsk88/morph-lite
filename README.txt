How to encode images:

Put your png images in the "img/sd_card_images" folder
Double-click the "scripts/encode_image" executable
The encoder will run, and your encoded images should be in the img_data folder

How to create an executable out of the encoder script:
1. cd to directory containing encoding script (i.e. encode_image.py)
2. Run command:
   pyinstaller --onefile encode_image.py
3. The resulting executable will be in the "scripts/dist/" directory
4. Copy "scripts/dist/encode_image.exe", and paste it in the "scripts/" directory