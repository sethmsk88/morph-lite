# Infinity Poi
## Image Encoder
### How to encode images:
1. Put your png images in the `"img/sd_card_images"` folder
1. Double-click the `"scripts/encode_image"` executable
1. The encoder will run, and your encoded images should be in the `img_data` folder

### How to create an executable out of the encoder script:
1. cd to directory containing encoding script (i.e. encode_image.py)
1. Run command:
   `pyinstaller --onefile encode_image.py`
3. The resulting executable will be in the `"scripts/dist/"` directory
4. Copy `"scripts/dist/encode_image.exe"`, and paste it in the `"scripts/"` directory

## Patterns / Modes
1. Group 1 - Color Scroll
   1. 5 colors
1. Group 2 - Images
   1. 8 images
1. Group 3 - Tracer
   1. 6 colors
1. Group 4 - Strobe
   1. 12 colors
1. Group 5 - Dot Dot Dash
   1. 7 colors
1. Group 6 - Zigzag
   1. 9 colors
1. Group 7 - Arrow
   1. Item 1
1. Group 8 - Twinkle
   1. Item 1
1. Group 9 - Test
   1. Item 1
1. Group 10 - Color Fade
   1. Item 1
1. Group 11 - Solid Colors
   1. Item 1
1. Group 12 - Demo 1
   1. Images - All
   2. Test - All
1. Group 13 - Demo 2
   1. Strobe - All
1. Group 14 - Demo 3
   1. Color Scroll - All Colors
   2. Solid Colors - All Colors
