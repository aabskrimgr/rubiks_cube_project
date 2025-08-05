# 🎮 Interactive Rubik's Cube

A fully functional 3D Rubik's Cube implemented in C++ using OpenGL, featuring smooth animations, realistic graphics, and complete cube mechanics.

![Rubik's Cube Demo](https://img.shields.io/badge/OpenGL-3.3-blue) ![C++](https://img.shields.io/badge/C++-17-blue) ![GLFW](https://img.shields.io/badge/GLFW-3.4-green) ![Platform](https://img.shields.io/badge/Platform-Windows-lightgrey)

## ✨ Features

- **🎯 Full Rubik's Cube Mechanics**: All six faces with proper rotation logic
- **🎨 Realistic 3D Graphics**: Enhanced colors, borders, and visual depth
- **⚡ Smooth Animations**: 300ms face rotations with visual feedback
- **🎮 Interactive Controls**: Mouse camera rotation and keyboard face controls
- **🔀 Scramble Mode**: Automatic cube scrambling with 20-30 random moves
- **🎪 Custom Key Behavior**: Specialized controls for U, L, B faces
- **💾 Memory Optimized**: Efficient GPU memory management to prevent crashes

## 🎮 Controls

### Camera Controls
- **Mouse**: Hold left button and drag to rotate the view around the cube

### Face Rotation Controls
| Key | Action | With Shift |
|-----|--------|------------|
| `R` | Right face clockwise | Right face counter-clockwise |
| `L` | Left face counter-clockwise | Left face clockwise |
| `U` | Up face counter-clockwise | Up face clockwise |
| `D` | Down face clockwise | Down face counter-clockwise |
| `F` | Front face clockwise | Front face counter-clockwise |
| `B` | Back face counter-clockwise | Back face clockwise |
| `S` | Scramble the cube | - |
| `ESC` | Exit application | - |

## 🛠️ Technical Details

### Built With
- **Language**: C++17
- **Graphics API**: OpenGL 3.3 Core Profile
- **Windowing**: GLFW 3.4
- **OpenGL Loading**: GLAD
- **Math**: Custom 4x4 matrix implementation
- **Compiler**: MinGW-w64 GCC

### Architecture
- **Cube State Management**: 3D array tracking color indices for each small cube face
- **Animation System**: Time-based smooth rotations with progress tracking
- **Rendering Pipeline**: Vertex/Fragment shaders with matrix transformations
- **Memory Management**: Proper OpenGL resource cleanup and buffer management

## 🚀 Building and Running

### Prerequisites
- MinGW-w64 GCC compiler
- GLFW 3.4 library
- OpenGL 3.3+ support

### Build Instructions
1. Clone the repository:
   ```bash
   git clone https://github.com/yourusername/rubiks-cube-project.git
   cd rubiks-cube-project
   ```

2. Compile the project:
   ```bash
   g++ -g -std=c++17 -Iinclude -Iinclude/GLFW -Iinclude/glm -Iinclude/glad -Llib src/main.cpp src/glad.c -lglfw3dll -lopengl32 -o cutable.exe
   ```

3. Run the executable:
   ```bash
   ./cutable.exe
   ```

### VS Code Setup
The project includes VS Code tasks for easy building:
- Use `Ctrl+Shift+P` → "Tasks: Run Build Task" to compile
- Build configuration is in `.vscode/tasks.json`

## 🎯 Project Structure

```
rubiks-cube-project/
├── src/
│   ├── main.cpp          # Main application and cube logic
│   └── glad.c            # OpenGL loader implementation
├── include/
│   ├── glad/
│   │   └── glad.h        # OpenGL function declarations
│   ├── GLFW/
│   │   ├── glfw3.h       # GLFW windowing library
│   │   └── glfw3native.h
│   └── KHR/
│       └── khrplatform.h # Khronos platform definitions
├── lib/
│   └── libglfw3dll.a     # GLFW library for MinGW
├── glfw3.dll             # GLFW runtime library
├── .gitignore           # Git ignore rules
└── README.md            # This file
```

## 🎨 Graphics Features

- **Enhanced Colors**: Vibrant, realistic Rubik's cube colors
- **Visual Depth**: Subtle brightness variations for 3D appearance
- **Clean Borders**: Dark borders between cube faces for definition
- **Anti-aliasing**: Smooth edges with MSAA
- **Face Culling**: Optimized rendering performance
- **Optimized Camera**: Perfect viewing angle for cube manipulation

## 🔧 Memory Optimization

The project includes several optimizations to prevent GPU memory issues:
- Proper OpenGL buffer cleanup and resource management
- Efficient vertex generation during animations
- Reduced polygon complexity for better performance
- Smart animation updates to minimize GPU usage

## 🎮 Gameplay

1. **Start**: The cube begins in a solved state
2. **Scramble**: Press `S` to automatically scramble the cube
3. **Solve**: Use face rotation keys to solve the cube
4. **Rotate View**: Drag with mouse to get the best angle
5. **Reset**: Restart the application for a fresh cube

## 🔄 Animation System

- **Duration**: 300ms smooth face rotations
- **Visual Sync**: Perfect synchronization between visual rotation and logical state
- **Face-Level Animation**: Entire faces rotate as units
- **Scramble Mode**: Automated sequence execution with timing delays

## 🐛 Known Issues

- GPU memory optimization implemented to prevent overflow errors
- Tested on Windows with MinGW-w64 compiler
- Requires OpenGL 3.3+ compatible graphics card

## 🤝 Contributing

Contributions are welcome! Feel free to:
- Report bugs
- Suggest new features
- Submit pull requests
- Improve documentation

## 📄 License

This project is open source and available under the [MIT License](LICENSE).

## 🎯 Future Enhancements

- [ ] Solve detection and victory animation
- [ ] Move history and undo functionality
- [ ] Timer for speedcubing
- [ ] Different cube sizes (2x2, 4x4, etc.)
- [ ] Save/load cube states
- [ ] Solver algorithm implementation
- [ ] Mobile platform support

---

*Built with ❤️ using C++ and OpenGL*
