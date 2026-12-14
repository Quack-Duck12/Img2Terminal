# Img2Terminal

Img2Terminal is a lightweight C terminal image viewer which renders images directly in the terminal using ANSI true-colour escape sequences.

## Requirements
  1. GCC or another compatible C compiler.
  2. GNU Make.
  3. A terminal supporting ANSI escape sequences and 24-bit true colour.
  4. UTF-8 terminal support for Unicode half-block characters.

## Building
  Clone the repository:
  ```bash
  git clone --depth=1 https://github.com/Quack-Duck12/Img2Terminal.git
  cd Img2Terminal
  ```
  Build using Make:
  ```bash
  make
  ```
  The executable will be generated in the `bin/` directory.

## Usage
  Pass the image path as a command-line argument:

  ```bash
  bin/Img2Terminal <image_path>
  ```

## Acknowledgments

- **Sean Barrett**
  - [stb_image](https://github.com/nothings/stb) - Image loading.
  - [stb_image_resize2](https://github.com/nothings/stb/blob/master/stb_image_resize2.h) - Image resizing.