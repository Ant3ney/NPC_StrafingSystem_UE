
-- ./project/.nvim.lua
-- A simple "Hello World" project-local config for Neovim

-- Print a message when the config loads
vim.notify("Hello World from this project's (StrafingPrototype) .nvim.lua!", vim.log.levels.INFO)

-- Define a project-local keymap
vim.keymap.set("n", "<leader>h", function()
  print("Hello from this project!")
end, { desc = "Say Hello World" })

vim.keymap.set("n", "<C-b>", function()
  -- Open a new horizontal split terminal
  vim.cmd("split term://cmd.exe")

  -- Send commands into the terminal
  vim.fn.chansend(vim.b.terminal_job_id, {
    "cd Scripts\r",
    "BuildEditorProject.bat\r",
  })
end, { desc = "Build editor project (run Scripts/BuildEditorProject.bat)" })

-- ./project/.nvim.lua
-- Hotkey: <leader>vb runs UnrealBuildTool to generate clang database

vim.keymap.set("n", "<leader>vb", function()
  -- Full UnrealBuildTool command + move step
  local cmd = [["C:\Program Files\Epic Games\UE_5.6\Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.exe" -mode=GenerateClangDatabase -project="C:\Users\antho\Desktop\AnthonysFolder\Games\Strafing_System\StrafingPrototype.uproject" -game -engine -OutputDir="C:\Users\antho\Desktop\AnthonysFolder\Games\Strafing_System\DevSpace\Anthony" StrafingPrototypeEditor Development Win64 && move /Y compile_commands.json DevSpace\Anthony\compile_commands.json]] 

  -- Open a new horizontal split terminal running cmd.exe
  vim.cmd("split term://cmd.exe")

  -- Send the command into the terminal
  vim.fn.chansend(vim.b.terminal_job_id, { cmd .. "\r" })
end, { desc = "Run UBT GenerateClangDatabase and move file" })

