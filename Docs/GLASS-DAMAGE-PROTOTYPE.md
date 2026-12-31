# Glass damage state prototype

UCRGlassDamageComponent provides per-window Intact, Cracked, and Shattered states. Assign each glass panel a separate collision primitive and configure crack and shatter impulse thresholds. Bind OnGlassStateChanged to swap materials or meshes for the appropriate visual state.

A shatter state currently hides the assigned primitive and disables its collision; it does not generate shards or falling fragments. RepairAllGlass restores visibility and collision. Tune thresholds against real vehicle scale and collision settings in Unreal Engine 5.4. This prototype has not been compiled or device-tested.
