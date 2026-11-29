/*
  Q Light Controller Plus - Unit test
  mcp_server_security_stubs.cpp

  Copyright (c) QLC+ contributors

  Licensed under the Apache License, Version 2.0 (the "License");
*/

#include "tool_registry.h"

void registerQueryTools(fastmcpp::tools::ToolManager &, Doc *, VCBridge *) {}
void registerFunctionTools(fastmcpp::tools::ToolManager &, Doc *, FunctionManager *) {}
void registerVCCreateTools(fastmcpp::tools::ToolManager &, Doc *, VCBridge *) {}
void registerVCUpdateTools(fastmcpp::tools::ToolManager &, Doc *, VCBridge *) {}
void registerVCInputTools(fastmcpp::tools::ToolManager &, Doc *, VCBridge *) {}
void registerVCLayoutTools(fastmcpp::tools::ToolManager &, Doc *, VCBridge *) {}
void registerIOTools(fastmcpp::tools::ToolManager &, Doc *) {}
void registerChannelTools(fastmcpp::tools::ToolManager &, Doc *) {}
void registerPaletteTools(fastmcpp::tools::ToolManager &, Doc *) {}
void registerFlowTools(fastmcpp::tools::ToolManager &, Doc *, FlowConsole *) {}
void registerWorkspaceTools(fastmcpp::tools::ToolManager &, Doc *, WorkspaceBridge *) {}
void registerStageTools(fastmcpp::tools::ToolManager &, Doc *) {}
void registerInputProfileTools(fastmcpp::tools::ToolManager &, Doc *) {}
void registerLiveTools(fastmcpp::tools::ToolManager &, Doc *) {}
void registerLiveControlTools(fastmcpp::tools::ToolManager &, Doc *, VCBridge *, WorkspaceBridge *) {}
void registerShowTools(fastmcpp::tools::ToolManager &, Doc *, VCBridge *) {}
void registerProfilingTools(fastmcpp::tools::ToolManager &) {}
void registerPrompts(fastmcpp::prompts::PromptManager &, Doc *, VCBridge *) {}
