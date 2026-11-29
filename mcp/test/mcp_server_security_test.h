/*
  Q Light Controller Plus - Unit test
  mcp_server_security_test.h

  Copyright (c) QLC+ contributors

  Licensed under the Apache License, Version 2.0 (the "License");
*/

#ifndef MCP_SERVER_SECURITY_TEST_H
#define MCP_SERVER_SECURITY_TEST_H

#include <QObject>

class McpServerSecurity_Test final : public QObject
{
    Q_OBJECT

private slots:
    void rejectsUntrustedHostAndOrigin();
};

#endif
