# LiveSmoke

LiveSmoke is a fullscreen, resizable OpenGL animation that displays a glass jar with glowing embers and rising smoke. The project is optimized for low-to-mid-range integrated GPUs and is buildable with CMake on Ubuntu.

![Reference Image](assets/reference_full.jpg)

## Features

-   **Real-time Smoke Simulation:** Procedural smoke generated using Fractal Brownian Motion (fBM) for a realistic, dynamic effect.
-   **Dynamic Embers:** Glowing embers with occasional "die-out" events for added realism.
-   **Automatic Asset Extraction:** The program automatically analyzes a reference image to extract the jar's silhouette and ember color palette. A procedural fallback is included if the extraction fails.
-   **Fullscreen and Resizable:** Starts in fullscreen by default, with an F11 toggle for windowed mode. The viewport and rendering adapt to any window size.
-   **Performance Tuning:** Includes a `--lowpower` mode to reduce rendering quality for less powerful hardware.

## Building and Running on Ubuntu

### Prerequisites

You will need `build-essential`, `cmake`, `libglfw3-dev`, and `libglm-dev`. You can install these with the following commands:

```bash
sudo apt update
sudo apt install build-essential cmake libglfw3-dev libglm-dev
```

### Build Steps

1.  **Clone the repository:**
    ```bash
    git clone <repository_url>
    cd LiveSmoke
    ```

2.  **Create a build directory:**
    ```bash
    mkdir build && cd build
    ```

3.  **Run CMake and build the project:**
    ```bash
    cmake ..
    make -j
    ```

### Running LiveSmoke

You can run the application from the `build` directory:

```bash
./LiveSmoke
```

#### Command-line Options

-   `--windowed`: Start the application in a window instead of fullscreen.
-   `--lowpower`: Enable low-power mode, which reduces the number of smoke octaves for better performance.

#### Example Usage

To run in windowed mode with low power settings:

```bash
./LiveSmoke --windowed --lowpower
```

#### Wallpaper Usage with `xwinwrap`

You can use `xwinwrap` to set the animation as your desktop wallpaper:

```bash
xwinwrap -g 1920x1080 -ni -s -nf -b -- ./LiveSmoke
```

## How It Works

The entire scene is rendered in a single pass using a fragment shader. The C++ application handles windowing, asset extraction, and shader management, while the GLSL shaders perform all the heavy lifting of procedural generation and rendering.

### Asset Extraction

On the first run, `LiveSmoke` will attempt to analyze `assets/reference_full.jpg` to:
1.  Locate the glass jar and create an alpha mask, which it saves to `assets/jar_extracted.png`.
2.  Sample the colors of the embers to create a dynamic color palette.

If this process fails, the application will fall back to a procedurally generated jar shape and a hardcoded ember color palette.
