-- Project entry file. The engine loads this first.
-- Lists the scripting language and the modules enabled for this game.
return {
    name = "Project",
    language = "lua",
    modules = {
        "combat",
        "enemies",
        "inventory",
    },
}