# Workshop development guide

Develop and verify each new mechanic in Workshop before connecting it to THALOS. Keep the same runtime code for both. Put scripted sequences and story consequences in the owning level. Start a test with F1, check a successful interaction, a miss and a reset, then repeat in a Windows Development build.

## Bindings

To opt a new level into the shared runtime, copy the three movable display actors from Workshop and rename their actor tags to `Kit_Aim`, `Kit_Menu` and `Kit_Hint`. Keep the horror character and add a PlayerStart. No map-name registration is needed. The inspection line and robot activate only when their matching assemblies are present. The original Workshop and Line03 still require their authored stations. THALOS keeps its own story controller.

For a standalone check, use Tools/BuildKitCheck.py once from the Unreal Python commandlet. It creates a separate local map under /Game/Developers/KitCheck04 without the conveyor, robot, lockers or arena. Run the README regression command on Developers/KitCheck04 using the editor build. The test aims at the medical case, heals and picks up the tin. This minimal map is excluded from packaged builds.

Give each interactive StaticMeshActor a unique actor tag `Kit_<id>`. Existing `QC_` and `Arrival_` tags still resolve in their respective maps. Use movable meshes for animated parts. Bindings are collected when the runtime starts. Keep referenced parts loaded for the life of the current scenario.

| System | Placement contract |
| --- | --- |
| Field interactions | Use a movable LooseStone, EnamelCup, Tin, Flask or FirstAid. A different mesh can opt in with an extra Throwable or HealthKit tag. Pickups have no collision. The supporting surface supplies collision. The same sweep samples drive the line and the flight. |
| Impact | The level receives the hit actor and position in Field.OnImpact. Return true to consume the item, false to put it back after the impact. Pair a blocking Target0 with a Signal0 indicator in Workshop. Repeat with unique matching suffixes. |
| Inspection | FInspectionStation uses the terminal as its origin and local axes. Move Terminal, Xray, Beam, the consecutively numbered Head actors starting at Head0 and the matching scenery as one assembly. The station drives the scan and grading logic in Workshop and Line03. |
| Lockers | FHideouts derives the seat and entrance from the movable door hinge. Use the existing locker geometry and hinge orientation, a Door index or an extra LockerDoor tag, and a matching body collider. |
| Type A | The bulkhead hinge anchors the breach animation and sound. Keep the articulated Type A assembly and Bulkhead0 together. Add consecutive Patrol0, Patrol1 etc. markers on navigable floor. Use a NavMeshBoundsVolume and collision on obstacles. Vision uses visibility traces. The overhead plan samples geometry at startup. |
| Timed input | FTimedAction accepts a press during the previously displayed window. The owning scenario supplies the clock and success or failure response. |
| Debug starts | The Workshop menu discovers StartArena, StartCrawl, StartClimb, StartRange and StartMedical markers. Position each at capsule center and set its yaw to face the action. |

The reusable props live in AssetKits/Sandbox.blend. The level is already assembled. BuildSandbox.py is an editor-only layout tool that updates the Lab04 actors by label and restores the authored positions. Apply intentional layout changes to the script before rerunning it. Its normal input is the imported Content/Kits/Sandbox library. For a missing Unreal asset, the importer expects an individual FBX at AssetKits/Sandbox/<name>.fbx, with the pivot at the origin. The pump room shell SM_OpenAnnex is a separate Unreal mesh.

## Architecture review

### Worker trial

FWorkshop opts into FWorkerMovement only in Workshop. Keep THALOS and Line03 unchanged during movement evaluation. The existing horror pawn retains collision, controller, sprint meter, camera and spotlight. The grounded launch uses the current gravity and the requested apex. Leave the inherited jump action disabled to avoid competing with the menu and belt sequence.

AssetKits/Worker.blend contains the skinned mesh and packed pixel atlas. Content/Kits/Worker contains the imported SK_Worker, texture, material and ABP_Worker. The latter is a local copy of the unarmed animation blueprint on the existing mannequin. The hidden source supplies ordinary locomotion and airborne poses. WorkerRig maps component-space rotations relative to each bind pose, solves the low stances procedurally and blends them in bone space. Sneaking and crawling are driven by distance traveled and local movement direction. The inspection camera reveals the full head.

For the next character, preserve the Mannequin hierarchy and joint names, bind in centimeters and swap the visible skeletal mesh in WorkerRig. Verify hand contact, foot placement and camera clearance on both ducts. The procedural poses target flat floors and the current proportions. Revisit ground traces and prone collision before shipping stairs, slopes or narrow corners.

### Traversal

The Worker trial samples solid collision in FTraversal on a grounded Space press. No special actor names or map positions are required. Use a vertical face and level top on one blocking component that responds to Pawn. Give a platform at least 75 cm of depth plus room for both hands and the upright capsule. Sprint rails need a solid collision proxy 4–42 cm deep with a walkable landing about one metre behind the rail. The capsule path is swept against surrounding geometry before the move and during travel. The measured support alone is excluded from that sweep. Keep supports static during traversal.

FTraversal holds the pull-up at the catch until fresh Space presses advance the pose. A pause of 0.85 seconds costs one press, then one more every 0.45 seconds until the worker hangs at rest. C releases the grip. Keep this interaction separate from the timed belt escape. Test held Space, partial progress, recovery, release and a second attempt.

The Workshop worker scales the pawn's sprint capacity to 125%. Grip energy starts at the remaining sprint time after takeoff. While hanging, spend one sixth of full stamina per second and suppress the pawn's passive refill. The last required tap secures the ledge. At zero the arms release, then character movement resumes in falling mode with clearance from the support. Test both a fresh and a tired approach. The four exhaustion sounds live in AssetKits/Worker and can be reimported with ImportBreaths.py.

TraversalPose drives the arms and legs from the same ledge and movement phase. Review the first-person support on the 105 cm pallet and the grip and release at 155 and 210 cm. The first-person shoulder and camera offsets frame the gloves relative to the ledge. The current poses assume Worker proportions. The observer view uses its own arm targets.

### Scaling the factory

The shared interactions are now exercised by two different rooms. Keep a single owner of input in each scenario so a click at the range cannot simultaneously grade a part at the terminal.

Before the next streamed sector, replace the startup binding snapshot with registration on load and unload, and persist collected items by stable instance ID. Exercise a round trip across a streaming boundary before relying on pickups across distant cells.

Before adding a second simultaneous robot or inspection line, scope the named parts to the assembly. At present one rig and one inspection line can be bound per scenario. Measure path queries and dynamic navigation rebuilds on the target machine before increasing the number of agents. Repeat the review after changes to movement, level streaming or the asset pipeline.
