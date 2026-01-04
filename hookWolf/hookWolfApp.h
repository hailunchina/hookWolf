#pragma once

#ifndef __AFXWIN_H__
	#error "在包含此文件之前包含 'pch.h' 以生成 PCH"
#endif

#include "resource.h"

class ChookWolfApp : public CWinApp
{
public:
	ChookWolfApp();

public:
	virtual BOOL InitInstance();

	DECLARE_MESSAGE_MAP()
};

