// LEVEL DEFINITIONS
// ============================================================================
const LevelDef LEVEL_DEFS[3][10] = {
    // Season 1
    {
        { "The Kite Chase", "Chase the lost kite across the skyline rooftops with Naya and Sol!", 550.0f, 0, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(0, 255, 255), "s1_kite_chase", "s1_cyber_token_rush" },
        { "Cyber Token Rush", "Collect at least 4 tokens in Cyber District!", 650.0f, 4, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(255, 0, 255), "s1_cyber_token_rush", "s1_skyline_summit" },
        { "Skyline Summit", "Reach the Ultimate Duet Finish (X >= 960)!", 960.0f, 0, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(255, 255, 255), "s1_skyline_summit", "s1_grid_runner" },
        { "Grid Runner", "Finish with average speed > 14m/s!", 500.0f, 0, 0.0f, 0.0f, 0.0f, false, 14.0f, 0, RGB(100, 100, 255), "s1_grid_runner", "s1_neon_alley" },
        { "Neon Alley", "Collect 5 tokens!", 450.0f, 5, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(255, 100, 255), "s1_neon_alley", "s2_dawn" }
    },
    // Season 2 (Locked until Season 1 completes)
    {
        { "Season 2 Dawn", "Finish the course in under 18 seconds!", 300.0f, 0, 18.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(255, 160, 60), "s2_dawn", "s2_token_hoarder" },
        { "Token Hoarder", "Collect at least 5 neon tokens!", 400.0f, 5, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(255, 215, 0), "s2_token_hoarder", "s2_flawless_flow" },
        { "Flawless Flow", "Finish with combo flow at least x1.5!", 450.0f, 0, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(255, 50, 150), "s2_flawless_flow", "s2_supercharger" },
        { "Supercharger", "Maintain at least 85% Sync during the run!", 500.0f, 0, 0.0f, 85.0f, 0.0f, false, 0.0f, 0, RGB(100, 255, 255), "s2_supercharger", "s2_stamina_preservation" },
        { "Stamina Preservation", "Finish with both runners above 75% stamina!", 550.0f, 0, 0.0f, 0.0f, 75.0f, false, 0.0f, 0, RGB(80, 255, 180), "s2_stamina_preservation", "s2_velocity_overdrive" },
        { "Velocity Overdrive", "Finish with average X speed above 16m/s!", 600.0f, 0, 0.0f, 0.0f, 0.0f, false, 16.0f, 0, RGB(255, 255, 0), "s2_velocity_overdrive", "s2_pinnacle_ascent" },
        { "Pinnacle Ascent", "Reach the Summit Ascent (X >= 750)!", 750.0f, 0, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(220, 220, 220), "s2_pinnacle_ascent", "s2_ultimate_laser_dodge" },
        { "Ultimate Laser Dodge", "Finish without getting hit by any lasers!", 800.0f, 0, 0.0f, 0.0f, 0.0f, true, 0.0f, 0, RGB(255, 80, 80), "s2_ultimate_laser_dodge", "s2_dragon_fire_alley" },
        { "Dragon Fire Alley", "Collect at least 6 tokens under heavy fire!", 880.0f, 6, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(255, 120, 0), "s2_dragon_fire_alley", "s2_grandmaster_duet" },
        { "Grandmaster Duet", "Finish the complete grandmaster course!", 960.0f, 6, 45.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(0, 255, 150), "s2_grandmaster_duet", "s3_smog_factory" }
    },
    // Season 3 (Locked until Season 2 completes)
    {
        { "Smog Factory", "Reach the central Silo (X >= 400)!", 400.0f, 0, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(80, 40, 120), "s3_smog_factory", "s3_gear_grinder" },
        { "Gear Grinder", "Maintain flow x1.4 through the gears!", 550.0f, 0, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(120, 60, 40), "s3_gear_grinder", "s3_midnight_transit" },
        { "Midnight Transit", "Collect 6 tokens in the dark!", 700.0f, 6, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(40, 40, 100), "s3_midnight_transit", "s3_neon_overflow" },
        { "Neon Overflow", "Perform 3 Sync Leaps!", 850.0f, 0, 0.0f, 0.0f, 0.0f, false, 0.0f, 3, RGB(255, 0, 255), "s3_neon_overflow", "s3_apex_singularity" },
        { "Apex Singularity", "Reach the ultimate industrial peak!", 960.0f, 8, 40.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(200, 50, 255), "s3_apex_singularity", "" }
    }
};

// ============================================================================

