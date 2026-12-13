Representation

The GameMap will store the whole railway track.

Each piece on the GameMap will have:
* An ID (or index)
* 2D position on the GameMap
* direction (angle)
* piece type ID
* joints; for each joint:
    * The target piece ID (or index)
    * The target joint
    * Both can be null at the same time if the piece is not connected on this joint
* state index; switches have multiple states
This representation is optimized for rendering.
An editor will later make sure that the joints have no/little gaps.

Piece Type
* joints; for each joint:
    * 2D position
    * direction (angle) pointing outwards from the piece
* states; only switches will have multiple states; for each state:
    * the visual representation; could be a sprite or vector graphics later;
        this field can point to the function that draws procedurally this piece for now
    * joints; for each joint:
        * A *curve* that represents the path a single point will move through when going across the piece
            between joints. The "single point" here will be a bogie of a loco or wagon, each of which can have at most 2 bogies. They can also have 1 if they're short. (Like a small steam loco.) The curve will be parameterized using [0-1].
        * The length of the curve (in mm); we need this when computing movements along the track
            Its value can be computed from the curve itself (so it's derived data)
        * The exit joint index (can be null for a buffer stop piece)

A curve
Can be either a line (straight section) or an arc (curved section).
A line is represented using the two endpoints (which will match the joint points).
The order of the points matter, the first is the starting point, the second is the end point.
An arc (actually a minor arc) is represented using two endpoints like the line but also a radius value (in mm). We could compute a point on the arc from a parameter between [0-1] like this:
startpoint + (endpoint-startpoint / 2) will give the midpoint, then rotate CW the (endpoint-startpoint)
vector (for (x,y) the result will be (y,-x)) and normalize it, then multiply by X where
X=sqrt(radius^2-length((endpoint-startpoint / 2))) to get to the origin of the arc.
If the radius is negative, we get to the origin by using CCW rotation.
Once we have the origin, we can compute the start and end angles using inverse trigonometric functions
and compute any point from parameter t=[0,1] on the arc by getting the angle first and then the point
using trig. functions.
For angle values my idea is to have values between [-pi,pi] where 0 is pointing to the right,
and the positive direction is CCW. (If that's not the usual direction, let's discuss.)
(If you know a simpler process to get any point on an arc from parameter t=[0,1], let's discuss it.)

With this representation, the pieces won't fit perfectly.
To fill in gaps, additional custom piece types will be introduced by the editor later.
For now it's ok if the bogies will "jump" across the gaps visually.

The position & direction of a bogie on the GameMap will be represented by:
* An ID (or index) of the piece
* Index of the entry joint; this is where the bogie entered the piece; together with the state, this index will select the curve
* the length already traveled on the curve; dividing this with the curve length will give the parameter
value for the curve
These should determine the direction too since the entry joint direction and the state already determines where we started from and where we're going.

A whole train on the track can be represented by the front bogie that moves. All the bogies behind that will be computed using the know distances between the bogies.
Each GameMap will store the initial front bogie for the train. (Let's start with a single train for now.)

Motion
A single real number can represent speed (mm/s)
Computing the next position most account for "jumping across" pieces.
(Not because of the high speed but because of the small custom pieces that will be introduced later to fill in gaps.)
No acceleration in the first version.

How to prevent going off the track?
Every time the front bogie is updated from the speed and elapsed time, all other bogies can be computed from front to the last. If any position is off the track, revert the front bogie to the previous position and set the speed to zero. This should ensure that the train can't go off track.
Each GameMap should ensure that this invariant is set when the GameMap is loaded. If it's not,
loading the GameMap should fail.

How to render the loco and the wagons?
I'd greatly simplify this. Render only the loco for now which will have a single bogie;
essentially a box whose center is the bogie.

