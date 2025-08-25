# CS 330 Final Project – 3D Scene

## Overview
This project is a 3D scene built in C++ using OpenGL, completed as the final project for CS 330.  
The goal was to replicate a 2D reference image using simple 3D primitives, textures, lighting, and full camera navigation.

## Features
- **3D Objects**
  - A table constructed from scaled cubes.
  - A lamp built with a cylinder base and cone shade.
  - A textured plane for the floor.
  - A textured frame representing wall artwork.
  - An additional sphere to demonstrate reflections and material control.

- **Textures**
  - Floor tiled with a paver texture.
  - Frame textured with stained glass artwork.
  - Textures are high resolution and accurately mapped.

- **Lighting**
  - Directional light simulating daylight.
  - Point light from the lamp with ambient, diffuse, and specular shading.

- **Camera Navigation**
  - Mouse: look around (pitch and yaw).
  - W / A / S / D: move forward, left, back, right.
  - Q / E: move down and up.
  - Scroll: adjust movement speed.
  - P key: toggle between perspective and orthographic views.
  - Esc: quit.

## Controls
- **W/A/S/D** → Move forward/left/back/right  
- **Q/E** → Move down/up  
- **Mouse** → Look around  
- **Scroll wheel** → Change speed  
- **P** → Switch perspective/orthographic  
- **Esc** → Exit program  

## File Structure

7-2_FinalProject/
│-- Source/ # C++ source files (SceneManager, ShaderManager, etc.)
│-- assets/
│ ├── shaders/ # vertex.glsl, fragment.glsl
│ ├── textures/ # floor and stained glass textures
│ └── reference/ # original reference image
│-- x64/Debug/ # compiled executable and assets for testing

## Requirements Met
- At least **four objects** built from primitives, with one composite object (the table).  
- At least **two textures** applied.  
- At least **two lights**, including a point light, using the Phong model.  
- Fully functional **camera navigation** across X, Y, Z axes with nuanced control.  
- Toggle between **perspective and orthographic** displays.  
- Modularized code using custom functions and clear comments.  

## How to Run
1. Build the solution in Visual Studio (Debug/x64).
2. Ensure the `/assets` folder is placed next to the executable (`7-2_FinalProject.exe`).
3. Launch the executable and navigate using the controls above.
