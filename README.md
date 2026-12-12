# VkRenderer

![](docs/images/screenshot.png)

## Context

This is a general-purpose Vulkan renderer with a small buffet's worth of engine features, in development from June 2026 to today (December 2026, at the time of writing).  It also contains an in-progress (currently) implementation of ["Real-time particle-simulation of snow on the GPU"](http://www.diva-portal.org/smash/record.jsf?pid=diva2:1320769) (2019).

## Controls

* `Left click` - lock mouse to window
* `ESC` - free mouse from window
* `Q` - quit
* `W,A,S,D` - move camera on xz-plane (relative to current looking direction if camera is in mouse-follow mode)
* `SHIFT, SPACE` - move camera on y-axis
* `C` - toggle camera mode
* `E` - cycle scenes

## How to build

Open a terminal in the directory containing `src/`.  Enter `./compile` to run the build script;  enter `./run` to run the program.  Note that the first time building may take a while since a bunch of headers need to precompile.

## AI disclaimer

This project (including any documentation, whatever) is written without the use of generative AI.  [All I have are my scruples](https://codeberg.org/ethical-foss/ai-free-foss-alternatives/src/branch/main/why_not_llms.md).
