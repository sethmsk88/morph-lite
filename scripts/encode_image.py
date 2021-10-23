#!/usr/bin/python
import PIL.Image as Image
import os

# Calculate gamma correction table, makes mid-range colors look 'right':
gamma = bytearray(256)
for i in range(256):
	gamma[i] = int(pow(float(i) / 255.0, 2.7) * 255.0 + 0.5)

# WARNING: The image height and width MUST match
# the height and width of the files in the image directory
img_width = 17
img_height = 18
img_num_pixels = img_height * img_width
img_dir_name = "img_18x17"
img_dir_path = "../img/" + img_dir_name + "/"
img_data_dir_path = "../img_data/"

# Open file to export data
img_data_filename = img_dir_name + ".h"

# Get number of image files in directory
num_images = len([name for name in os.listdir(img_dir_path) if os.path.isfile(os.path.join(img_dir_path, name))])

# img_name = filename.split('.')[0]
# img_data_filename = img_name + "_img_data.h"
out_file = open(img_data_dir_path + img_data_filename, 'w')

# write the image height, width, and pixel count
out_file.write('const int ' + img_dir_name + '_numPixels = ' + str(img_num_pixels) + ";\n")

# write the image data array declaration
out_file.write('const PROGMEM uint32_t ' + img_dir_name + '_data[]['+str(img_num_pixels)+"] = {\n")

img_i = 0
for filename in os.listdir(img_dir_path):
	print('Encoding ' + filename) # TESTING

	# Load image in RGB format and get dimensions:
	img = Image.open(img_dir_path + filename).convert("RGB")
	pixels = img.load() # load the image data
	# width = img.size[0]
	# height = img.size[1]

	# Set padding for format function so hex values are printed with leading zeros when necessary
	padded_hex_format = "{0:0{1}X}"
	padding = 2

	out_file.write('{')

	for x in range(img_width):			# For each column of image...
		for y in range(img_height):		# For each pixel in column...
			value = pixels[x, y]    	# Read pixel in image
			
			# Convert rgb values to hex
			r_hex = padded_hex_format.format(gamma[value[1]], padding)
			g_hex = padded_hex_format.format(gamma[value[0]], padding)
			b_hex = padded_hex_format.format(gamma[value[2]], padding)

			# Write hex values to file as a 32-bit hex color code
			out_file.write('0x' + g_hex + r_hex + b_hex)

			# Print a comma if this is not the last pixel in the image
			if x < (img_width - 1) or y < (img_height - 1):
				out_file.write(',')

	out_file.write('}')
	# Print a comma if this is not the last image in the directory
	img_i = img_i + 1
	if img_i < num_images:
		out_file.write(',')
	out_file.write("\n")

out_file.write('};')
out_file.close()

# write image dimensions to file on the first line (e.g. rows,columns)
# out_file.write(str(height) + ',' + str(width) + "\n")



# Export RGB values one column at a time
# Because we're preparing data directly for the strip, it's necessary to work in its native order.
# for x in range(width):			# For each column of image...
	# for y in range(height):		# For each pixel in column...
		# value = pixels[x, y]    # Read pixel in image
				
		# print out the RGB values for each pixel, then export to file
		# out_file.write(str(gamma[value[0]]) + ',' + str(gamma[value[1]]) + ',' + str(gamma[value[2]]))

# out_file.close()
