# DigSite architecture

A short tour of how the pieces fit together. See the [README](../README.md) for the class list.

## Class diagram

```mermaid
classDiagram
    direction LR

    class AExcavatorPawn {
        TuningData
        Input actions
        HandleDrive() / HandleSwing() ...
        SnapToGround()
    }
    class UExcavatorArmComponent {
        DriveJoint(Joint, Input, Dt)
        GetJointAngle(Joint)
        OnJointMoved
    }
    class UBucketComponent {
        Load / Capacity
        IsTipped()
        OnLoadChanged
        OnEmptied
    }
    class UExcavatorTuningData {
        Swing / Boom / Arm / Bucket
        Drive speeds
        BucketCapacity, DumpTiltAngle
    }
    class ADiggableGround {
        DigCellsInBox()
        OnCellsDug
    }
    class ADumpZone {
        ReceiveLoad()
        OnLoadReceived
    }
    class ADigSiteGameMode {
        RoundDurationSeconds
        TargetScore
    }
    class ADigSiteGameState {
        Score, SecondsRemaining, RoundState
        OnScoreChanged
        OnTimeRemainingChanged
        OnRoundStateChanged
    }
    class ADigSitePlayerController {
        DefaultMappingContext
        HUDWidgetClass
    }
    class UDigSiteHUDWidget {
        BindWidget texts + bar
    }

    AExcavatorPawn *-- UExcavatorArmComponent
    AExcavatorPawn *-- UBucketComponent
    AExcavatorPawn ..> UExcavatorTuningData : reads
    UBucketComponent ..> ADiggableGround : DigCellsInBox
    UBucketComponent ..> ADumpZone : ReceiveLoad
    ADigSiteGameMode ..> ADumpZone : binds OnLoadReceived
    ADigSiteGameMode --> ADigSiteGameState : writes
    ADigSitePlayerController --> UDigSiteHUDWidget : creates
    UDigSiteHUDWidget ..> ADigSiteGameState : binds
    UDigSiteHUDWidget ..> UBucketComponent : binds OnLoadChanged
```

## The excavator

The pawn is a chain of scene components. Each joint is a pivot; meshes hang off the pivots, so rotating a pivot carries everything after it:

```
Chassis (box, root, Pawn collision)
├── LeftTrack, RightTrack
└── SwingPivot ............ yaw    (swing)
    ├── UpperBody, Cab, CameraBoom → Camera
    └── BoomPivot ......... pitch  (boom)
        └── ArmPivot ...... pitch  (arm)
            └── BucketPivot pitch  (bucket)
                └── Bucket (UBucketComponent) → LoadMesh
```

`UExcavatorArmComponent` holds the pivot, tuning and current angle for each joint. `DriveJoint` does three things: add `input × speed × dt`, clamp (or wrap, for the swing), and set the pivot's relative rotation. If the joint is held against a limit, nothing is applied or broadcast.

Driving is the same idea at the actor level: rotate for turn input, move forward for throttle input, both swept against the world, then a line trace snaps the chassis to the ground.

## One dig-and-dump cycle

```mermaid
sequenceDiagram
    participant Input as Enhanced Input
    participant Pawn as AExcavatorPawn
    participant Arm as UExcavatorArmComponent
    participant Bucket as UBucketComponent
    participant Ground as ADiggableGround
    participant Zone as ADumpZone
    participant Mode as ADigSiteGameMode
    participant State as ADigSiteGameState
    participant HUD as UDigSiteHUDWidget

    Input->>Pawn: IA_Boom Triggered (each frame held)
    Pawn->>Arm: DriveJoint(Boom, value, dt)
    Arm->>Arm: clamp, SetRelativeRotation
    Note over Bucket: child transform changes
    Bucket->>Bucket: TransformUpdated → EvaluateBucket()
    Bucket->>Ground: DigCellsInBox(box, capacity left)
    Ground-->>Bucket: cells removed
    Bucket->>HUD: OnLoadChanged

    Input->>Pawn: IA_Bucket Triggered (tip)
    Pawn->>Arm: DriveJoint(Bucket, ...)
    Bucket->>Bucket: IsTipped() and over a dump zone
    Bucket->>Zone: ReceiveLoad(cells)
    Zone->>Mode: OnLoadReceived(cells, points)
    Mode->>State: AddScore(points)
    State->>HUD: OnScoreChanged
    Mode->>Mode: score >= target → EndRound(won)
```

## Design notes

- **No gameplay Tick.** Held axes fire `Triggered` every frame on their own, overlaps and transform updates are events, the countdown is a one-second timer, and the HUD only changes when a delegate fires.
- **Dependencies point one way.** The bucket knows the ground and the dump zone. The dump zone doesn't know the game mode; the game mode subscribes to it. The HUD reads state and never writes it.
- **The soil grid is a lookup, not a physics object.** Cells have no collision. The ground has one box that the bucket overlaps (and that blocks the chassis). On each bucket move it maps the bucket's bounds to a small range of grid cells and tests only those cell centres against the bucket's oriented box.
- **Stable instance indices.** Removed cells are collapsed to zero scale instead of removed from the Instanced Static Mesh, so cell index and instance index always match.
- **Grid state is built in `PostInitializeComponents`.** That runs before initial overlaps and `BeginPlay` for both spawned and level-loaded actors. An earlier version rebuilt the grid in `BeginPlay`, which undid any dig made by an initial overlap. The bucket integration test caught it.
- **Tip angle, not joint angle, decides dumping.** The bucket checks how far its own up axis has tipped from world up, so the rule holds whatever the boom and arm are doing.
- **Tuning falls back to class defaults.** A missing data asset logs a warning and the machine still works.
