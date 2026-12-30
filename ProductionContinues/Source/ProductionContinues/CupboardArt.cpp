#include "WorkshopCupboard.h"
#include "LabSurface.h"

// Floor-centred, doors facing +Y. Keep the two shoulder faces at X = +/-49 cm.
void BuildWorkshopCupboard(FLabParts& Parts)
{
    const FLinearColor Ink(.031f,.033f,.027f), Edge(.134f,.159f,.15f), Paint(.24f,.32f,.28f),
                       Steel(.41f,.42f,.38f), Rust(.235f,.077f,.033f);

    // Recessed plinth, dark carcass, folded sill and overhanging top.
    Parts.Box({0,-1,4.5},{92,46,9},Ink);
    Parts.Box({0,-1,5.5},{91,47,5},Edge);
    Parts.Box({0,-3.25,95},{96,45.5,174},Edge);
    Parts.Box({0,19.5,95},{93,1.8,172},Ink);
    Parts.Box({0,-.5,9},{98,52,2.4},Edge);
    Parts.Box({0,-.5,181.5},{97,52,2.6},Ink);
    Parts.Box({0,-.5,184.3},{98,53,3.4},Paint);
    Parts.Box({0,25.9,183.1},{97,.6,.7},Steel);

    for (double S:{-1.,1.})
    {
        // The large unbroken side sheet sits proud of the rear and front returns.
        Parts.Box({48*S,-1.7,95.3},{2,45.4,170.8},Paint);
        Parts.Box({47.4*S,22.3,95.3},{2.8,3.6,170.6},Edge);
        Parts.Box({47.8*S,23.9,95.3},{1.6,1.2,170.6},Paint);
        Parts.Box({47.6*S,-25.5,95.3},{2,2.6,170.6},Edge);
        Parts.Box({23*S,-26.3,95.3},{3,1.4,170.6},Paint);

        const double X=23.1*S;
        Parts.Box({X,20.7,95.2},{45,2,169.2},Paint);
        // Stiffening bead around the broad pressed centre panel.
        Parts.Box({25*S,21.75,92},{33,.5,106},Edge);
        Parts.Box({25*S,22.05,92},{30.8,.5,103.8},Paint);
        for (double Z:{17.,149.})
        {
            // Punched slots under sloping lips. Leave the dark throat visible from below.
            for (int I=0;I<5;++I)
            {
                const double H=Z+I*4.2;
                Parts.Box({X,21.8,H},{31,.6,2.9},Ink);
                Parts.Box({X,22.35,H+.86},{31.6,1.1,1.95},Paint,{0,0,-34});
            }
        }

        // Three rolled knuckles and short hinge leaves on each door.
        for (double Z:{24.,95.,166.})
        {
            Parts.Box({44.8*S,22.75,Z},{4.2,2.7,5.6},Edge);
            Parts.Rod({46*S,24.3,Z-4},{46*S,24.3,Z+4},.94,Steel);
            Parts.Box({46*S,25.2,Z+.6},{1.3,.4,.7},Ink);
        }

        // Return bends, finger clearance and two worn fasteners per pull.
        const double Grip=5.1*S;
        Parts.Box({Grip,21.8,102},{5.4,.8,26},Ink);
        Parts.Box({Grip,22.24,102},{4.4,.4,24.6},Edge);
        for (double D:{-1.,1.})
        {
            Parts.Box({Grip,24.1,102+8*D},{2.1,4.4,2.2},Steel);
            Parts.Disc({Grip,22.5,102+10.5*D},.6,.45,Steel,{0,90,0});
        }
        Parts.Rod({Grip,26.1,93.2},{Grip,26.1,110.8},.9,Steel);

        // Abrasion at the front fold and floor seam, concentrated on one corner.
        const double Wear=S>0?14.:6.;
        Parts.Box({48.8*S,21.6,10.4+Wear*.5},{.28,1.1,Wear},Rust);
        Parts.Box({48.84*S,21.4,10.6+Wear},{.32,.56,3.6},Steel);
        Parts.Box({S*(45-Wear*.5),21.81,11.4},{Wear,.46,1.5},Rust);
        Parts.Box({41*S,21.92,13.2},{2.7,.45,2.5},Rust);
        Parts.Box({S*(42-Wear),21.79,11.1},{4.6,.4,.76},Steel);
    }

    // Only the active leaf carries the barrel lock. No bright interaction colour.
    Parts.Disc({5.1,22.22,84},2.4,1.4,Steel,{0,90,0});
    Parts.Box({5.1,22.95,84},{.65,.32,2.7},Ink);
    Parts.Box({37,22.34,88},{6.8,.46,1.1},Rust,{-12,0,0});
    Parts.Box({34.1,22.47,88.6},{2.3,.46,.58},Steel,{-12,0,0});
}
