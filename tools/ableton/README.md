# Ableton tools (finish once Ableton Live is installed)

Not built yet on purpose: both routes depend on your exact Live version.

1. **Live control (recommended).** Install AbletonMCP (https://github.com/ahujasid/ableton-mcp): copy its Remote Script into Live's MIDI Remote Scripts folder, pick it as a Control Surface in Live's Preferences > Link, Tempo & MIDI, then uncomment the `mcpServers` block in `.claude/agents/composer.md`. The Composer builds the set in the open Live session from the .mid files; you press Save.
2. **Headless fallback.** Save an empty "studio template" Live Set here as `studio_template.als` (your instruments, return tracks, tempo 120). A `midi_to_als.py` script can then inject MIDI clips into a copy of it. Ask Claude to write it against that template, since the .als XML changes between Live versions.

Until then, the Composer's .mid files drag straight into any Live Set.
