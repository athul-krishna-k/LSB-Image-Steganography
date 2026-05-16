# LSB Image Steganography in C

A C-based application developed to securely hide and retrieve secret messages inside BMP image files using the Least Significant Bit (LSB) steganography technique. The project demonstrates file handling, bit manipulation, and image processing concepts in C.

## Features
- Encode secret text messages into BMP images
- Decode and retrieve hidden messages from stego images
- Uses Least Significant Bit (LSB) substitution technique
- Supports BMP image format
- Command-line based execution
- Efficient bit-level data manipulation
- Preserves image quality after encoding

## Technologies Used
- C Programming
- File Handling
- Bit Manipulation
- BMP Image Processing

## Project Structure
- `encode.c` → Encoding functionality
- `decode.c` → Decoding functionality
- `encode.h` → Encoding function declarations
- `decode.h` → Decoding function declarations
- `common.h` → Common definitions and macros

## Working Principle
The Least Significant Bit (LSB) of image pixel bytes is modified to store secret message bits without causing noticeable visual changes in the image. During decoding, the embedded bits are extracted and reconstructed into the original secret message.

## Encoding

```bash
./steganography -e test.bmp secret.txt stego.bmp
```

## Decoding

```bash
./steganography -d stego.bmp output.txt
```

## Applications
- Secure communication
- Information hiding
- Digital watermarking
- Cybersecurity learning

## Output
The program generates a stego image containing hidden secret data while preserving the original image appearance.
