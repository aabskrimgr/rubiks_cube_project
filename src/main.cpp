#include <iostream>
#include <vector>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include "glad/glad.h"
#include "GLFW/glfw3.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

using namespace std;

// Vertex shader source
const char* vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;

out vec3 ourColor;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    ourColor = aColor;
}
)";

// Fragment shader source
const char* fragmentShaderSource = R"(
#version 330 core
out vec4 FragColor;
in vec3 ourColor;

void main()
{
    FragColor = vec4(ourColor, 1.0);
}
)";

// Camera variables
float cameraX = 0.6f, cameraY = -0.4f;  // Better centered viewing angle
float lastX = 400.0f, lastY = 300.0f;
bool firstMouse = true;

// Cube interaction variables
bool isRotating = false;
float rotationAngle = 0.0f;
int currentFace = -1; // -1 means no face selected
float rotationSpeed = 2.0f;
bool keyPressed[6] = {false}; // Track key states for faces (R, L, U, D, F, B)

// Simple 4x4 Matrix
struct Mat4 {
    float m[16];
    
    Mat4() {
        for(int i = 0; i < 16; i++) m[i] = 0.0f;
        m[0] = m[5] = m[10] = m[15] = 1.0f; // Identity
    }
    
    static Mat4 perspective(float fov, float aspect, float near, float far) {
        Mat4 result;
        float tanHalfFov = tan(fov / 2.0f);
        result.m[0] = 1.0f / (aspect * tanHalfFov);
        result.m[5] = 1.0f / tanHalfFov;
        result.m[10] = -(far + near) / (far - near);
        result.m[11] = -1.0f;
        result.m[14] = -(2.0f * far * near) / (far - near);
        result.m[15] = 0.0f;
        return result;
    }
    
    static Mat4 lookAt(float eyeX, float eyeY, float eyeZ,
                       float centerX, float centerY, float centerZ,
                       float upX, float upY, float upZ) {
        Mat4 result;
        
        float fx = centerX - eyeX;
        float fy = centerY - eyeY;
        float fz = centerZ - eyeZ;
        float flen = sqrt(fx*fx + fy*fy + fz*fz);
        fx /= flen; fy /= flen; fz /= flen;
        
        float rx = fy * upZ - fz * upY;
        float ry = fz * upX - fx * upZ;
        float rz = fx * upY - fy * upX;
        float rlen = sqrt(rx*rx + ry*ry + rz*rz);
        rx /= rlen; ry /= rlen; rz /= rlen;
        
        float ux = ry * fz - rz * fy;
        float uy = rz * fx - rx * fz;
        float uz = rx * fy - ry * fx;
        
        result.m[0] = rx; result.m[4] = ux; result.m[8] = -fx; result.m[12] = -(rx*eyeX + ux*eyeY - fx*eyeZ);
        result.m[1] = ry; result.m[5] = uy; result.m[9] = -fy; result.m[13] = -(ry*eyeX + uy*eyeY - fy*eyeZ);
        result.m[2] = rz; result.m[6] = uz; result.m[10] = -fz; result.m[14] = -(rz*eyeX + uz*eyeY - fz*eyeZ);
        result.m[3] = 0; result.m[7] = 0; result.m[11] = 0; result.m[15] = 1;
        
        return result;
    }
    
    static Mat4 rotateX(float angle) {
        Mat4 result;
        float c = cos(angle);
        float s = sin(angle);
        result.m[5] = c; result.m[6] = s;
        result.m[9] = -s; result.m[10] = c;
        return result;
    }
    
    static Mat4 rotateY(float angle) {
        Mat4 result;
        float c = cos(angle);
        float s = sin(angle);
        result.m[0] = c; result.m[2] = -s;
        result.m[8] = s; result.m[10] = c;
        return result;
    }
    
    static Mat4 rotateZ(float angle) {
        Mat4 result;
        float c = cos(angle);
        float s = sin(angle);
        result.m[0] = c; result.m[1] = s;
        result.m[4] = -s; result.m[5] = c;
        return result;
    }
    
    Mat4 operator*(const Mat4& other) const {
        Mat4 result;
        for(int i = 0; i < 4; i++) {
            for(int j = 0; j < 4; j++) {
                result.m[i*4 + j] = 0;
                for(int k = 0; k < 4; k++) {
                    result.m[i*4 + j] += m[i*4 + k] * other.m[k*4 + j];
                }
            }
        }
        return result;
    }
};

class SimpleCube {
private:
    unsigned int VAO, VBO;
    unsigned int shaderProgram;
    vector<float> vertices;
    
    // Rubik's cube state - 3x3x3 grid of colors for each small cube
    int cubeState[3][3][3][6]; // [x][y][z][face] = color_index
    
    // Animation variables
    bool isAnimating;
    int animatingFace;
    bool animatingClockwise;
    float animationProgress;
    float animationDuration;      // Duration of animation in seconds
    
    // Cube state for smooth animation
    int originalCubeState[3][3][3][6];  // Store original state during animation
    
    // Scramble mode variables
    bool isScrambling;
    vector<pair<int, bool>> scrambleSequence;  // face, clockwise
    int currentScrambleMove;
    float scrambleDelay;
    float scrambleTimer;
    
    // Rubik's cube colors - more vibrant and realistic
    float colors[6][3] = {
        {0.95f, 0.95f, 0.95f}, // White (slightly off-white)
        {1.0f, 0.4f, 0.0f},    // Orange (more vibrant)
        {0.0f, 0.8f, 0.2f},    // Green (more vibrant)
        {0.9f, 0.1f, 0.1f},    // Red (deeper red)
        {0.0f, 0.3f, 0.9f},    // Blue (deeper blue)
        {1.0f, 0.9f, 0.0f}     // Yellow (more golden)
    };
    
public:
    SimpleCube() {
        // Initialize OpenGL object IDs
        VAO = 0;
        VBO = 0;
        
        isAnimating = false;
        animatingFace = -1;
        animatingClockwise = true;
        animationProgress = 0.0f;
        animationDuration = 0.3f;  // 300ms animation
        
        // Initialize scramble variables
        isScrambling = false;
        currentScrambleMove = 0;
        scrambleDelay = 0.4f;  // 400ms between scramble moves
        scrambleTimer = 0.0f;
        
        initShaders();
        initializeCubeState();
        generateCube();
        setupBuffers();
    }
    
    ~SimpleCube() {
        // Clean up OpenGL resources
        if(VAO != 0) {
            glDeleteVertexArrays(1, &VAO);
        }
        if(VBO != 0) {
            glDeleteBuffers(1, &VBO);
        }
        if(shaderProgram != 0) {
            glDeleteProgram(shaderProgram);
        }
    }
    
    void initShaders() {
        // Vertex shader
        unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
        glCompileShader(vertexShader);
        
        // Fragment shader
        unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
        glCompileShader(fragmentShader);
        
        // Shader program
        shaderProgram = glCreateProgram();
        glAttachShader(shaderProgram, vertexShader);
        glAttachShader(shaderProgram, fragmentShader);
        glLinkProgram(shaderProgram);
        
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
    }
    
    void initializeCubeState() {
        // Initialize cube state - each small cube has 6 faces with initial colors
        // Use a more systematic approach: only exterior faces get their proper colors
        for(int x = 0; x < 3; x++) {
            for(int y = 0; y < 3; y++) {
                for(int z = 0; z < 3; z++) {
                    // Initialize all faces to black (0) first
                    for(int f = 0; f < 6; f++) {
                        cubeState[x][y][z][f] = 0; // Default to white/black
                    }
                    
                    // Only set colors for faces that are actually visible on the exterior
                    if(z == 2) cubeState[x][y][z][0] = 2; // Front face -> Green
                    if(z == 0) cubeState[x][y][z][1] = 4; // Back face -> Blue
                    if(x == 0) cubeState[x][y][z][2] = 1; // Left face -> Orange
                    if(x == 2) cubeState[x][y][z][3] = 3; // Right face -> Red
                    if(y == 0) cubeState[x][y][z][4] = 5; // Bottom face -> Yellow
                    if(y == 2) cubeState[x][y][z][5] = 0; // Top face -> White
                }
            }
        }
    }
    
    void rotateFace(int face, bool clockwise) {
        if(isAnimating) return; // Only prevent if already animating, allow during scrambling
        
        // Store original state for animation
        for(int x = 0; x < 3; x++) {
            for(int y = 0; y < 3; y++) {
                for(int z = 0; z < 3; z++) {
                    for(int f = 0; f < 6; f++) {
                        originalCubeState[x][y][z][f] = cubeState[x][y][z][f];
                    }
                }
            }
        }
        
        isAnimating = true;
        animatingFace = face;
        animatingClockwise = clockwise;
        animationProgress = 0.0f;
    }
    
    void updateAnimation(float deltaTime) {
        // Update scramble mode
        if(isScrambling) {
            scrambleTimer += deltaTime;
            
            if(!isAnimating && scrambleTimer >= scrambleDelay) {
                if(currentScrambleMove < scrambleSequence.size()) {
                    // Execute next scramble move
                    auto move = scrambleSequence[currentScrambleMove];
                    rotateFace(move.first, move.second);
                    currentScrambleMove++;
                    scrambleTimer = 0.0f;
                } else {
                    // Scramble complete
                    isScrambling = false;
                    scrambleSequence.clear();
                    currentScrambleMove = 0;
                    cout << "Scramble complete! Good luck solving it!" << endl;
                }
            }
        }
        
        if(!isAnimating) return;
        
        animationProgress += deltaTime / animationDuration;
        
        if(animationProgress >= 1.0f) {
            // Animation complete, apply the rotation to cube state
            animationProgress = 1.0f;
            applyFaceRotation(animatingFace, animatingClockwise);
            isAnimating = false;
            
            // Regenerate geometry only once when animation completes
            generateCube();
            setupBuffers();
        } else {
            // Only regenerate geometry during animation for smooth visual updates
            generateCube();
            setupBuffers();
        }
    }
    
    void scrambleCube() {
        if(isAnimating || isScrambling) return; // Don't scramble if already busy
        
        // Generate random scramble sequence (20-30 moves)
        int numMoves = 20 + rand() % 11; // 20-30 moves
        scrambleSequence.clear();
        
        int lastFace = -1; // Prevent same face twice in a row
        int lastAxis = -1; // Prevent opposite faces in a row (R-L, U-D, F-B)
        
        for(int i = 0; i < numMoves; i++) {
            int face;
            int axis;
            
            do {
                face = rand() % 6; // 0=R, 1=L, 2=U, 3=D, 4=F, 5=B
                axis = face / 2;   // 0=X-axis(R/L), 1=Y-axis(U/D), 2=Z-axis(F/B)
            } while(face == lastFace || axis == lastAxis);
            
            bool clockwise = (rand() % 2) == 0;
            scrambleSequence.push_back(make_pair(face, clockwise));
            
            lastFace = face;
            lastAxis = axis;
        }
        
        isScrambling = true;
        currentScrambleMove = 0;
        scrambleTimer = 0.0f;
        
        cout << "Starting scramble with " << numMoves << " moves..." << endl;
    }
    
    void applyFaceRotation(int face, bool clockwise) {
        // Create temporary storage for the face being rotated
        int temp[3][3][6];
        
        // Copy the face that's being rotated
        for(int i = 0; i < 3; i++) {
            for(int j = 0; j < 3; j++) {
                for(int f = 0; f < 6; f++) {
                    switch(face) {
                        case 0: temp[i][j][f] = cubeState[2][i][j][f]; break; // Right face
                        case 1: temp[i][j][f] = cubeState[0][i][j][f]; break; // Left face
                        case 2: temp[i][j][f] = cubeState[i][2][j][f]; break; // Up face
                        case 3: temp[i][j][f] = cubeState[i][0][j][f]; break; // Down face
                        case 4: temp[i][j][f] = cubeState[i][j][2][f]; break; // Front face
                        case 5: temp[i][j][f] = cubeState[i][j][0][f]; break; // Back face
                    }
                }
            }
        }
        
        // Apply the rotation
        for(int i = 0; i < 3; i++) {
            for(int j = 0; j < 3; j++) {
                int newI, newJ;
                if(clockwise) {
                    newI = j;
                    newJ = 2-i;
                } else {
                    newI = 2-j;
                    newJ = i;
                }
                
                // Place the cube in its new position with rotated colors
                switch(face) {
                    case 0: // Right face
                        for(int f = 0; f < 6; f++) {
                            cubeState[2][newI][newJ][f] = temp[i][j][f];
                        }
                        // Rotate the cube's colors for this face
                        if(clockwise) {
                            cubeState[2][newI][newJ][0] = temp[i][j][4]; // Front ← Bottom
                            cubeState[2][newI][newJ][1] = temp[i][j][5]; // Back ← Top
                            cubeState[2][newI][newJ][4] = temp[i][j][1]; // Bottom ← Back
                            cubeState[2][newI][newJ][5] = temp[i][j][0]; // Top ← Front
                        } else {
                            cubeState[2][newI][newJ][0] = temp[i][j][5]; // Front ← Top
                            cubeState[2][newI][newJ][1] = temp[i][j][4]; // Back ← Bottom
                            cubeState[2][newI][newJ][4] = temp[i][j][0]; // Bottom ← Front
                            cubeState[2][newI][newJ][5] = temp[i][j][1]; // Top ← Back
                        }
                        break;
                        
                    case 1: // Left face
                        for(int f = 0; f < 6; f++) {
                            cubeState[0][newI][newJ][f] = temp[i][j][f];
                        }
                        if(clockwise) {
                            cubeState[0][newI][newJ][0] = temp[i][j][4]; // Front ← Bottom
                            cubeState[0][newI][newJ][1] = temp[i][j][5]; // Back ← Top
                            cubeState[0][newI][newJ][4] = temp[i][j][1]; // Bottom ← Back
                            cubeState[0][newI][newJ][5] = temp[i][j][0]; // Top ← Front
                        } else {
                            cubeState[0][newI][newJ][0] = temp[i][j][5]; // Front ← Top
                            cubeState[0][newI][newJ][1] = temp[i][j][4]; // Back ← Bottom
                            cubeState[0][newI][newJ][4] = temp[i][j][0]; // Bottom ← Front
                            cubeState[0][newI][newJ][5] = temp[i][j][1]; // Top ← Back
                        }
                        break;
                        
                    case 2: // Up face
                        for(int f = 0; f < 6; f++) {
                            cubeState[newI][2][newJ][f] = temp[i][j][f];
                        }
                        if(clockwise) {
                            cubeState[newI][2][newJ][0] = temp[i][j][2]; // Front ← Left
                            cubeState[newI][2][newJ][1] = temp[i][j][3]; // Back ← Right
                            cubeState[newI][2][newJ][2] = temp[i][j][1]; // Left ← Back
                            cubeState[newI][2][newJ][3] = temp[i][j][0]; // Right ← Front
                        } else {
                            cubeState[newI][2][newJ][0] = temp[i][j][3]; // Front ← Right
                            cubeState[newI][2][newJ][1] = temp[i][j][2]; // Back ← Left
                            cubeState[newI][2][newJ][2] = temp[i][j][0]; // Left ← Front
                            cubeState[newI][2][newJ][3] = temp[i][j][1]; // Right ← Back
                        }
                        break;
                        
                    case 3: // Down face
                        for(int f = 0; f < 6; f++) {
                            cubeState[newI][0][newJ][f] = temp[i][j][f];
                        }
                        if(clockwise) {
                            cubeState[newI][0][newJ][0] = temp[i][j][2]; // Front ← Left
                            cubeState[newI][0][newJ][1] = temp[i][j][3]; // Back ← Right
                            cubeState[newI][0][newJ][2] = temp[i][j][1]; // Left ← Back
                            cubeState[newI][0][newJ][3] = temp[i][j][0]; // Right ← Front
                        } else {
                            cubeState[newI][0][newJ][0] = temp[i][j][3]; // Front ← Right
                            cubeState[newI][0][newJ][1] = temp[i][j][2]; // Back ← Left
                            cubeState[newI][0][newJ][2] = temp[i][j][0]; // Left ← Front
                            cubeState[newI][0][newJ][3] = temp[i][j][1]; // Right ← Back
                        }
                        break;
                        
                    case 4: // Front face
                        for(int f = 0; f < 6; f++) {
                            cubeState[newI][newJ][2][f] = temp[i][j][f];
                        }
                        if(clockwise) {
                            cubeState[newI][newJ][2][2] = temp[i][j][4]; // Left ← Bottom
                            cubeState[newI][newJ][2][3] = temp[i][j][5]; // Right ← Top
                            cubeState[newI][newJ][2][4] = temp[i][j][3]; // Bottom ← Right
                            cubeState[newI][newJ][2][5] = temp[i][j][2]; // Top ← Left
                        } else {
                            cubeState[newI][newJ][2][2] = temp[i][j][5]; // Left ← Top
                            cubeState[newI][newJ][2][3] = temp[i][j][4]; // Right ← Bottom
                            cubeState[newI][newJ][2][4] = temp[i][j][2]; // Bottom ← Left
                            cubeState[newI][newJ][2][5] = temp[i][j][3]; // Top ← Right
                        }
                        break;
                        
                    case 5: // Back face
                        for(int f = 0; f < 6; f++) {
                            cubeState[newI][newJ][0][f] = temp[i][j][f];
                        }
                        if(clockwise) {
                            cubeState[newI][newJ][0][2] = temp[i][j][4]; // Left ← Bottom
                            cubeState[newI][newJ][0][3] = temp[i][j][5]; // Right ← Top
                            cubeState[newI][newJ][0][4] = temp[i][j][3]; // Bottom ← Right
                            cubeState[newI][newJ][0][5] = temp[i][j][2]; // Top ← Left
                        } else {
                            cubeState[newI][newJ][0][2] = temp[i][j][5]; // Left ← Top
                            cubeState[newI][newJ][0][3] = temp[i][j][4]; // Right ← Bottom
                            cubeState[newI][newJ][0][4] = temp[i][j][2]; // Bottom ← Left
                            cubeState[newI][newJ][0][5] = temp[i][j][3]; // Top ← Right
                        }
                        break;
                }
            }
        }
    }
    
    void generateCube() {
        vertices.clear();
        
        // Generate 3x3x3 Rubik's cube
        for(int x = 0; x < 3; x++) {
            for(int y = 0; y < 3; y++) {
                for(int z = 0; z < 3; z++) {
                    // Skip the center cube (not visible)
                    if(x == 1 && y == 1 && z == 1) continue;
                    
                    float posX = (x - 1) * 1.1f;
                    float posY = (y - 1) * 1.1f; 
                    float posZ = (z - 1) * 1.1f;
                    
                    // Apply rotation during animation
                    bool shouldRotate = false;
                    if(isAnimating) {
                        shouldRotate = isPartOfAnimatingFace(x, y, z, animatingFace);
                    }
                    
                    addSmallCube(posX, posY, posZ, x, y, z, shouldRotate);
                }
            }
        }
    }
    
    bool isPartOfAnimatingFace(int x, int y, int z, int face) {
        switch(face) {
            case 0: return x == 2; // Right face
            case 1: return x == 0; // Left face
            case 2: return y == 2; // Up face
            case 3: return y == 0; // Down face
            case 4: return z == 2; // Front face
            case 5: return z == 0; // Back face
        }
        return false;
    }
    
    void addSmallCube(float x, float y, float z, int gridX, int gridY, int gridZ, bool shouldRotate = false) {
        // Apply smooth rotation to the entire face during animation
        if(shouldRotate && isAnimating) {
            float angle = animationProgress * M_PI / 2.0f; // 90 degrees
            if(!animatingClockwise) angle = -angle;
            
            // Calculate rotation around the face's center (face rotates as a whole)
            switch(animatingFace) {
                case 0: // Right face - rotate around X=2 plane
                    {
                        float cy = y, cz = z;
                        // Reverse visual rotation to match color logic
                        angle = -angle;
                        y = cy * cos(angle) - cz * sin(angle);
                        z = cy * sin(angle) + cz * cos(angle);
                    }
                    break;
                case 1: // Left face - rotate around X=0 plane
                    {
                        float cy = y, cz = z;
                        // Reverse visual rotation to match color logic
                        angle = -angle;
                        y = cy * cos(angle) - cz * sin(angle);
                        z = cy * sin(angle) + cz * cos(angle);
                    }
                    break;
                case 2: // Up face - rotate around Y=2 plane
                    {
                        float cx = x, cz = z;
                        x = cx * cos(angle) + cz * sin(angle);
                        z = -cx * sin(angle) + cz * cos(angle);
                    }
                    break;
                case 3: // Down face - rotate around Y=0 plane
                    {
                        float cx = x, cz = z;
                        x = cx * cos(angle) + cz * sin(angle);
                        z = -cx * sin(angle) + cz * cos(angle);
                    }
                    break;
                case 4: // Front face - rotate around Z=2 plane
                    {
                        float cx = x, cy = y;
                        // Reverse visual rotation to match color logic
                        angle = -angle;
                        x = cx * cos(angle) - cy * sin(angle);
                        y = cx * sin(angle) + cy * cos(angle);
                    }
                    break;
                case 5: // Back face - rotate around Z=0 plane
                    {
                        float cx = x, cy = y;
                        // Reverse visual rotation to match color logic
                        angle = -angle;
                        x = cx * cos(angle) - cy * sin(angle);
                        y = cx * sin(angle) + cy * cos(angle);
                    }
                    break;
            }
        }
        
        float size = 0.46f;      // Slightly smaller cubes for better gaps
        float border = 0.02f;    // Thinner borders to reduce vertex count
        float gap = 0.01f;       // Smaller gap between faces
        
        // Define cube vertices for each face (6 vertices per face, 18 coordinates per face)
        float faceVertices[6][18] = {
            // Front face (Green) - 6 vertices * 3 coordinates = 18 values
            {x-size, y-size, z+size, x+size, y-size, z+size, x+size, y+size, z+size,
             x+size, y+size, z+size, x-size, y+size, z+size, x-size, y-size, z+size},
            // Back face (Blue)
            {x-size, y-size, z-size, x-size, y+size, z-size, x+size, y+size, z-size,
             x+size, y+size, z-size, x+size, y-size, z-size, x-size, y-size, z-size},
            // Left face (Orange)
            {x-size, y+size, z+size, x-size, y+size, z-size, x-size, y-size, z-size,
             x-size, y-size, z-size, x-size, y-size, z+size, x-size, y+size, z+size},
            // Right face (Red)
            {x+size, y+size, z+size, x+size, y-size, z-size, x+size, y+size, z-size,
             x+size, y-size, z-size, x+size, y+size, z+size, x+size, y-size, z+size},
            // Bottom face (Yellow)
            {x-size, y-size, z-size, x+size, y-size, z-size, x+size, y-size, z+size,
             x+size, y-size, z+size, x-size, y-size, z+size, x-size, y-size, z-size},
            // Top face (White)
            {x-size, y+size, z-size, x-size, y+size, z+size, x+size, y+size, z+size,
             x+size, y+size, z+size, x+size, y+size, z-size, x-size, y+size, z-size}
        };
        
        // Border vertices (more inset for cleaner look)
        float borderVertices[6][18] = {
            // Front face border
            {x-size+border, y-size+border, z+size+gap, x+size-border, y-size+border, z+size+gap, x+size-border, y+size-border, z+size+gap,
             x+size-border, y+size-border, z+size+gap, x-size+border, y+size-border, z+size+gap, x-size+border, y-size+border, z+size+gap},
            // Back face border
            {x-size+border, y-size+border, z-size-gap, x-size+border, y+size-border, z-size-gap, x+size-border, y+size-border, z-size-gap,
             x+size-border, y+size-border, z-size-gap, x+size-border, y-size+border, z-size-gap, x-size+border, y-size+border, z-size-gap},
            // Left face border
            {x-size-gap, y+size-border, z+size-border, x-size-gap, y+size-border, z-size+border, x-size-gap, y-size+border, z-size+border,
             x-size-gap, y-size+border, z-size+border, x-size-gap, y-size+border, z+size-border, x-size-gap, y+size-border, z+size-border},
            // Right face border
            {x+size+gap, y+size-border, z+size-border, x+size+gap, y-size+border, z-size+border, x+size+gap, y+size-border, z-size+border,
             x+size+gap, y-size+border, z-size+border, x+size+gap, y+size-border, z+size-border, x+size+gap, y-size+border, z+size-border},
            // Bottom face border
            {x-size+border, y-size-gap, z-size+border, x+size-border, y-size-gap, z-size+border, x+size-border, y-size-gap, z+size-border,
             x+size-border, y-size-gap, z+size-border, x-size+border, y-size-gap, z+size-border, x-size+border, y-size-gap, z-size+border},
            // Top face border
            {x-size+border, y+size+gap, z-size+border, x-size+border, y+size+gap, z+size-border, x+size-border, y+size+gap, z+size-border,
             x+size-border, y+size+gap, z+size-border, x+size-border, y+size+gap, z-size+border, x-size+border, y+size+gap, z-size+border}
        };
        
        // Add each face
        for(int face = 0; face < 6; face++) {
            int colorIndex = getFaceColor(gridX, gridY, gridZ, face);
            
            // First, add the black border (full face)
            for(int i = 0; i < 6; i++) {
                // Position
                vertices.push_back(faceVertices[face][i*3]);
                vertices.push_back(faceVertices[face][i*3 + 1]);
                vertices.push_back(faceVertices[face][i*3 + 2]);
                
                // Black color for border
                vertices.push_back(0.05f); // R - Very dark gray instead of pure black
                vertices.push_back(0.05f); // G
                vertices.push_back(0.05f); // B
            }
            
            // Then, add the colored center (slightly smaller)
            for(int i = 0; i < 6; i++) {
                // Position (inset)
                vertices.push_back(borderVertices[face][i*3]);
                vertices.push_back(borderVertices[face][i*3 + 1]);
                vertices.push_back(borderVertices[face][i*3 + 2]);
                
                // Color with slight brightness variation for depth
                float brightness = 0.9f + 0.1f * (float)rand() / RAND_MAX; // Small random variation
                vertices.push_back(colors[colorIndex][0] * brightness);
                vertices.push_back(colors[colorIndex][1] * brightness);
                vertices.push_back(colors[colorIndex][2] * brightness);
            }
        }
    }
    
    int getFaceColor(int x, int y, int z, int face) {
        // Return the color from the cube state
        return cubeState[x][y][z][face];
    }
    
    void setupBuffers() {
        // Clean up existing buffers to prevent memory leaks
        if(VAO != 0) {
            glDeleteVertexArrays(1, &VAO);
            VAO = 0;
        }
        if(VBO != 0) {
            glDeleteBuffers(1, &VBO);
            VBO = 0;
        }
        
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
        
        // Position attribute
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        
        // Color attribute
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);
    }
    
    void render() {
        glUseProgram(shaderProgram);
        
        // Set up transformation matrices with better camera positioning
        Mat4 model = Mat4::rotateX(cameraY) * Mat4::rotateY(cameraX);
        Mat4 view = Mat4::lookAt(0.0f, 0.0f, 8.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);
        Mat4 projection = Mat4::perspective(45.0f * M_PI / 180.0f, 800.0f/600.0f, 0.1f, 100.0f);
        
        // Upload matrices to shader
        unsigned int modelLoc = glGetUniformLocation(shaderProgram, "model");
        unsigned int viewLoc = glGetUniformLocation(shaderProgram, "view");
        unsigned int projLoc = glGetUniformLocation(shaderProgram, "projection");
        
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, model.m);
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, view.m);
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, projection.m);
        
        // Draw the cube
        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, vertices.size() / 6);
    }
};

void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
        if (firstMouse) {
            lastX = xpos;
            lastY = ypos;
            firstMouse = false;
        }

        float xoffset = xpos - lastX;
        float yoffset = lastY - ypos;
        lastX = xpos;
        lastY = ypos;

        float sensitivity = 0.01f;
        xoffset *= sensitivity;
        yoffset *= sensitivity;

        cameraX += xoffset;
        cameraY += yoffset;

        // Limit vertical rotation
        if(cameraY > 1.5f) cameraY = 1.5f;
        if(cameraY < -1.5f) cameraY = -1.5f;
    } else {
        firstMouse = true;
    }
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    SimpleCube* cube = static_cast<SimpleCube*>(glfwGetWindowUserPointer(window));
    if(!cube) return;
    
    if (action == GLFW_PRESS) {
        bool shift = (mods & GLFW_MOD_SHIFT) != 0;
        
        switch(key) {
            case GLFW_KEY_R: // Right face
                cube->rotateFace(0, !shift);
                break;
            case GLFW_KEY_L: // Left face - flipped behavior
                cube->rotateFace(1, shift);  // Now: no-shift = counter-clockwise, shift = clockwise
                break;
            case GLFW_KEY_U: // Up face - flipped behavior
                cube->rotateFace(2, shift);  // Now: no-shift = counter-clockwise, shift = clockwise
                break;
            case GLFW_KEY_D: // Down face
                cube->rotateFace(3, !shift);
                break;
            case GLFW_KEY_F: // Front face
                cube->rotateFace(4, !shift);
                break;
            case GLFW_KEY_B: // Back face - flipped behavior
                cube->rotateFace(5, shift);  // Now: no-shift = counter-clockwise, shift = clockwise
                break;
            case GLFW_KEY_S: // Scramble
                cube->scrambleCube();
                break;
        }
    }
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

int main() {
    // Initialize random seed for scrambling
    srand(time(NULL));
    
    // Initialize GLFW
    if (!glfwInit()) {
        cout << "Failed to initialize GLFW" << endl;
        return -1;
    }

    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Create window
    GLFWwindow* window = glfwCreateWindow(800, 600, "Simple Rubik's Cube", NULL, NULL);
    if (window == NULL) {
        cout << "Failed to create GLFW window" << endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);

    // Load OpenGL
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        cout << "Failed to initialize GLAD" << endl;
        return -1;
    }

    // Set callbacks
    glViewport(0, 0, 800, 600);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetKeyCallback(window, key_callback);

    // Enable depth testing and other visual enhancements
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE); // Anti-aliasing
    glDepthFunc(GL_LESS);
    
    // Enable face culling for better performance
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    // Create cube
    SimpleCube cube;
    
    // Set cube pointer for keyboard callback
    glfwSetWindowUserPointer(window, &cube);

    cout << "=== FUNCTIONAL RUBIK'S CUBE ===" << endl;
    cout << "Hold LEFT MOUSE button and drag to rotate the cube view" << endl;
    cout << "Use keyboard keys to rotate faces:" << endl;
    cout << "  R = Right clockwise, Shift+R = Right counter-clockwise" << endl;
    cout << "  L = Left counter-clockwise, Shift+L = Left clockwise" << endl;
    cout << "  U = Up counter-clockwise, Shift+U = Up clockwise" << endl;
    cout << "  D = Down clockwise, Shift+D = Down counter-clockwise" << endl;
    cout << "  F = Front clockwise, Shift+F = Front counter-clockwise" << endl;
    cout << "  B = Back counter-clockwise, Shift+B = Back clockwise" << endl;
    cout << "  S = SCRAMBLE the cube (automatic sequence)" << endl;
    cout << "ESC to exit" << endl;
    cout << "=================================" << endl;

    // Timing variables
    float lastTime = glfwGetTime();

    // Main render loop
    while (!glfwWindowShouldClose(window)) {
        // Calculate delta time
        float currentTime = glfwGetTime();
        float deltaTime = currentTime - lastTime;
        lastTime = currentTime;
        
        // Handle ESC key
        if(glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, true);
        }

        // Update cube animation
        cube.updateAnimation(deltaTime);

        // Clear screen with a nice dark background
        glClearColor(0.15f, 0.15f, 0.2f, 1.0f);  // Dark blue-gray background
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Render cube
        cube.render();

        // Swap buffers and poll events
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}