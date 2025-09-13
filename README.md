# Phase Space Visualization for Bouncing Red Cubes

A comprehensive study and visualization project exploring the chaotic dynamics of bouncing geometric shapes with asymmetric damage systems. This repository contains implementations across multiple dimensions (1D, 2D, 3D) to understand phase space behavior and fractal boundary structures.

## Project Overview

This project originated from studying a Reddit animation of two squares bouncing like DVD screensavers, where colored sides deal damage on collision. The simulation showed fractal boundaries in phase space.

## Fractal Phase Space Visualizations

The 2D bouncing squares system seems to generate fractal boundaries

![Fractal Winners Map](redSquares2D/fractal2.png)

![Fractal Winners Map](redSquares2D/fractal_detailed_winners.png)

*High-resolution winner map (400x300) showing intricate fractal boundaries between regions where Square 1 (red), Square 2 (blue), or draws (white) occur*

![Fractal Combined View](redSquares2D/fractal_detailed_combined.png)
*Combined visualization overlaying winner information with collision intensity, revealing the complex chaotic structure*

### 1. 2D Bouncing Squares (`redSquares2D/`)

The most faithful recreation of the original Reddit animation and the primary focus for phase space analysis.

**Building & Running:**
```bash
cd redSquares2D
make all
./redsquares2d          # Interactive simulation
./analysis2d --help     # Phase space analysis tool
```

**Phase Space Analysis:**
```bash
# Quick fractal generation
./analysis2d --quick --output fractal_quick

# High-resolution analysis
./analysis2d --image-width 400 --image-height 300 --output detailed

# Custom parameters
./analysis2d --boundary 800x600 --speed 150 --fixed-pos 200,150
```

### 2. 1D Continuous Oscillator (`simplified-and-continuous/`)

A simplified continuous model that captures the essential dynamics.

**Mathematical Model:**
```
ẋᵢ = vᵢ
v̇ᵢ = (1/m) * F_total,i
ḢP_H = -α|F_int| * σ(L/2 - (x_H+x_V)/2, k_damage)
ḢP_V = -α|F_int| * σ((x_H+x_V)/2 - L/2, k_damage)
```
**Building & Running:**
```bash
cd simplified-and-continuous
make
./oscillator
```

**Controls:**
- TAB: Switch between Normal/Parameter Edit/Statistics modes
- Mouse: Drag sliders to adjust parameters in real-time
- G: Toggle HP graph display
- F1: Start/Stop trajectory recording
- F2: Export analysis report
