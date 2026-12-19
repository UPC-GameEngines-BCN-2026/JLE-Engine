# JLE ENGINE

Made by [Jia Hao Zhao](https://github.com/JiaHaoZhao05), [Luying Bao Cheng](https://github.com/Luigi-box) and [Erik Argemí Chinchilla](https://github.com/ErikArgemi).



https://github.com/UPC-GameEngines-BCN-2026/JLE-Engine

This is a game engine made for our Videogame engine course for 3D videogames.



## Controls:

#### Camera Controls:

*(MOUSE MUST BE HOVERING ON THE SCENE SCREEN)*

* Keep \[Right Mouse Button] pressed to enable FPS-like movement:

  * \[WASD]: forward, left, down, and right movement.
  * Move \[Mouse] to look around.
  * \[QE]: to move up and down respectively.
  * \[Shift]: speed boost.
* \[Scroll]: zoom in and out.
* \[F]: focus on selected object.
* \[Alt] + \[Left Mouse Button]: to orbit around the selected object.
* \[Middle Mouse Button]: to pan the camera.

#### Transform Controls:

*(MUST HAVE GAME OBJECT SELECTED)*

* \[W]: Translate Gizmo
* \[E]: Rotation Gizmo
* \[R]: Scale Gizmo

#### Other Controls:

* \[X]: Quit

#### How to see frustrum culling and octree

1. Create a new camera: Configuration window -> Camera -> Create camera
2. Select the new camera and in the Inspector press the "Set culling camera" button.
3. Finally, activate the debug draw: Configuration window -> Debug -> Debug draw. This also activates the octree debug draw.

#### How to see in-game time

Configuration window -> Game time.
Here you can set the "time scale" and see related values.
