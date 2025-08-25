# CS 330 – Computational Graphics and Visualization

## Overview
This repository contains my coursework and final artifacts for **CS 330: Computational Graphics and Visualization**.  
It showcases a fully realized **3D scene** built with OpenGL/C++ along with a written **Design Decisions** document. Together, these demonstrate my process and proficiency in computational graphics and visualization.

---

## Repository Contents
- **3D_Scene/** or **3D_Scene.zip** – Final project files (source, textures, build assets).
- **Design_Decisions.docx** – Explanation of major design and development choices.
- **README.md** – Journal reflection and portfolio summary.

> Note: If you are viewing this as part of my SNHU portfolio submission, the two required artifacts are the **3D Scene** (folder or ZIP) and the **Design Decisions** document.

---

## Reflection (Module Eight Journal)

### How do I approach designing software?
I start by clarifying requirements and decomposing the problem into systems and components. For the 3D scene, I treated **geometry**, **materials/textures**, **lighting**, and **camera/navigation** as separate modules with clear responsibilities, then composed them into a coherent world.

### What new design skills has your work on the project helped you to craft?
This project strengthened my skills in **spatial composition**, **UV/texture mapping**, **camera system design**, and **lighting models** (ambient/diffuse/specular). I also improved at choosing data structures for meshes and organizing rendering code for clarity and reuse.

### What design process did you follow for your project work?
I followed an **iterative, reference-driven process**:
1) Start from a 2D reference and block out primitives (cubes, cylinders, prisms).  
2) Apply transformations (translate/scale/rotate) to establish proportions and composition.  
3) Add materials and textures; then tune normals and UVs.  
4) Integrate lighting and refine values.  
5) Polish with interaction (camera controls) and final clean up.

### How could tactics from your design approach be applied in future work?
The tactics—**blocking → iterate → polish**, plus modular architecture—transfer directly to UI design, game level design, simulations, and any complex software where incremental delivery reduces risk.

---

### How do I approach developing programs?
I develop in **small, testable increments**. I isolate features (input, camera, shaders, mesh loading) and verify each in a minimal scene before integrating. I rely on logging and visual checks (wireframe, axis helpers) to debug transformations and rendering.

### What new development strategies did you use while working on your 3D scene?
- **Incremental rendering** (start with wireframe, then materials, then lighting).  
- **Parameterization** for camera speed/FOV/light intensity to speed iteration.  
- **Reusable helpers** for shader compilation, texture loading, and mesh creation.

### How did iteration factor into your development?
Iteration was central. Each milestone layered in new capability—first geometry, then textures, then lighting and controls—while refactoring for readability and maintainability after each step.

### How has your approach to developing code evolved throughout the milestones?
My code evolved from monolithic prototypes to **modular classes** (e.g., `Camera`, `Shader`, `SceneManager`) with clearer interfaces, better comments, and consistent naming—leading to faster debugging and more reliable builds.

---

### How can computer science help me in reaching my goals?
Computer science equips me with **algorithmic thinking, software design, and systems knowledge** to build interactive experiences—essential for my goals in software engineering and applied graphics/AI.

### How do computational graphics and visualizations apply to my future educational pathway?
They deepen my understanding of **linear algebra, transformations, shading, and GPU pipelines**, which I can apply to advanced work in **graphics, simulation, and AI/robotics visualization**.

### How do computational graphics and visualizations apply to my future professional pathway?
These skills translate to **game/engine development, AR/VR, simulation, scientific visualization, and UI/UX for 3D interfaces**, making me effective at communicating complex spatial information and building immersive products.

---

## How to View / Run
1. Clone the repository:
   ```bash
   git clone https://github.com/<your-username>/cs330-Content.git
   cd cs330-Content
   ```
2. If using the ZIP artifact, extract `3D_Scene.zip` and open the supplied project (e.g., Visual Studio solution).  
3. Ensure required libraries (GLFW, GLEW/GLAD, stb_image, GLM) are available per the project configuration.  
4. Build and run the executable; use the readme comments in the code to access camera controls.

---

## Author
**Julliane Pamfilo**  
Southern New Hampshire University — CS 330
