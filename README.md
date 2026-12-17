# Image Steganography Using LSB Encoding and Decoding

## Project Overview

Image Steganography is a command-line application developed in C that hides confidential information inside a BMP image using the **Least Significant Bit (LSB) technique**.

The project allows users to encode a secret file into a 24-bit BMP image and retrieve the original file through the decoding process.

The main objective is to hide information inside an image without making noticeable changes to its visual appearance.

Unlike ordinary encryption, which transforms readable information into an unreadable format, steganography hides the existence of the information itself.

## Project Objectives

- Understand the concept of image steganography.
- Implement LSB-based encoding and decoding.
- Perform bitwise operations to hide and extract data.
- Understand binary file handling in C.
- Work with file pointers and command-line arguments.
- Implement structured encoding and decoding operations.
- Validate image capacity before hiding secret information.

## Features

- Hide a secret file inside a BMP image.
- Extract hidden information from a stego image.
- Support for 24-bit BMP images.
- Preserve the BMP header and original image dimensions.
- Store the secret file extension and file size within the image.
- Use a magic string to identify encoded images.
- Support custom output filenames.
- Validate input files and available image capacity.
- Perform binary file operations using standard C library functions.

## Technologies Used

| Technology | Purpose |
|---|---|
| C Programming | Core implementation |
| Bitwise Operators | LSB encoding and decoding |
| File Handling | Binary file operations |
| Pointers | File and memory management |
| Command-Line Arguments | User interaction |
| GCC Compiler | Compilation |
| Linux / Ubuntu | Development environment |
| Git & GitHub | Version control |

## Project Structure

```text
Image-Steganography/
│
├── main.c
├── encode.c
├── encode.h
├── decode.c
├── decode.h
├── common.h
├── types.h
│
├── beautiful.bmp
│
├── .gitignore
├── README.md
└── LICENSE
```

## Working Principle

This project uses the Least Significant Bit (LSB) technique.

Each byte of the secret file is converted into 8 bits. These bits are stored in the least significant bits of 8 consecutive image bytes.

For example:

Original image byte:

```text
10110100
```

Secret data bit:

```text
1
```

Modified image byte:

```text
10110101
```

Only the least significant bit changes, helping maintain the visual appearance of the original image.

### Encoding Process

The encoding process hides the following information in the image:

1. Magic String (`#*`) – identifies the encoded image.
2. Secret File Extension Size – stores the extension length.
3. Secret File Extension – stores the original file extension, such as `.txt`.
4. Secret File Size – stores the original file size.
5. Secret File Data – stores the actual contents of the secret file.

The original BMP header is copied unchanged. The remaining image data is also preserved after encoding.

### Decoding Process

The decoding process retrieves the hidden information in the same order:

1. Open and validate the stego BMP image.
2. Decode and verify the magic string.
3. Retrieve the secret file extension size.
4. Retrieve the original file extension.
5. Retrieve the secret file size.
6. Extract the hidden file data.
7. Write the recovered information into an output file.

The original secret file can then be accessed using the recovered output.

## Compilation

Make sure GCC is installed on your Linux system.

```bash
gcc main.c encode.c decode.c -o steganography
```

## Execution

### 1. Encoding

To hide a secret file inside a BMP image:

```bash
./steganography -e beautiful.bmp secret.txt
```

To specify a custom output image:

```bash
./steganography -e beautiful.bmp secret.txt stego.bmp
```

**Output:** A new BMP image containing the hidden secret file.

### 2. Decoding

To retrieve the hidden file:

```bash
./steganography -d stego.bmp
```

By default, the recovered file is created using the name `decoded` followed by its original extension.

For example:

```text
decoded.txt
```

To specify a custom output filename:

```bash
./steganography -d stego.bmp recovered.txt
```

**Output:** The original hidden file is recovered successfully.

## Example

**Input Files**

```text
beautiful.bmp
secret.txt
```

Contents of `secret.txt`:

```text
hello
```

**Encoding Command**

```bash
./steganography -e beautiful.bmp secret.txt stego.bmp
```

**Decoding Command**

```bash
./steganography -d stego.bmp recovered.txt
```

**Recovered File Content**

```text
hello
```

The recovered file contains the original secret data.

## Important C Concepts Implemented

- Bitwise AND (`&`) and OR (`|`) operations.
- Bit shifting operations.
- Least Significant Bit manipulation.
- Pointers and structures.
- Binary file handling using `fopen()`, `fread()` and `fwrite()`.
- File positioning using `fseek()` and `rewind()`.
- File size calculation.
- Command-line argument validation.
- Modular programming using header and source files.

## Limitations

- Supports standard 24-bit BMP images.
- Secret file extensions are limited to four characters, including the dot.
- The secret file must fit within the available image capacity.
- The stored secret file size uses a 32-bit representation.
- The project hides data but does not encrypt it.

## Author

**Prashant Vilas Bashetti**

Electronics and Telecommunication Engineering

**Project:** Image Steganography

**Programming Language:** C

**Training:** Emertxe Information Technologies

## License

This project is licensed under the MIT License. See the [LICENSE](LICENSE) file for details.