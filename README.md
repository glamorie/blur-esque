# Blur-Esque
Transparency effect that samples points on an image to create a kernel that can be used to generate a blur-like effect.

# How it works
- The source image is used to generate the kernel. Each sample contains a color and a position normalized to the source image dimensions. In this example, we use the desktop wallpaper as the source image and divide it into tiles, with the color of each tile derived from its center.
-  For each target pixel, the distance to each sample is used to compute a weight. The weighted average of the samples determines the pixel’s color.
- We use a Gaussian kernel for weighting to ensure that the samples near the pixel contribute more to the final color.
- Computing the weighted average over all samples can be expensive, so we optimize by defining a radius that limits which samples are considered. We identify the tile corresponding to the target pixel, then use the radius to select neighboring tiles, apply the weights, and compute the weighted average.
- Using a radius reduces the number of computations per pixel. Increasing the number of samples does not significantly affect performance as long as the radius remains the same.
- This “fake blur” can replace a standard blur for large radii, producing a visually similar effect. For small radii, a normal blur is preferable.
- This method is suitable for transparency effects because it reduces fine details while still highlighting the dominant visual patterns of the image.
- Increase in the number of samples just converges to bullshit.

# Building
- This example is only supported on windows.
- It samples the desktop wallpaper and the output is blended with a rgba(33, 33, 33, 0.84)
- Launch *x64 Native Tools Command Prompt for VS [YR]*
- Run *build.bat* or *run.bat* to build and run.