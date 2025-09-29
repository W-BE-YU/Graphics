#include <windows.h>
#include "MessageHandler.h"
#include "resource.h"
#include "Graphic.h"
#include "GeoDefine.h"
#include "GeometryFactory.h"

enum OperationType {
	otNone, otDrawRectangle, otDrawRectangleOutline,
	otDrawLine, otDrawPolyline, otDrawPolygon, otDrawPolygonOutline,
	otDrawCircle, otDrawEllipse
};

OperationType g_OperationType = otNone;//当前操作类型
Layer* g_pLayer = NULL;

///处理菜单消息
void handleMenuMessage(int menuID)
{
	switch (menuID)
	{
	case ID_2D_DRAW_RECT:
		g_OperationType = otDrawRectangle;
		setRubberMode(rmRectangle);
		setCursor(csArrow);
		break;
	case ID_2D_DRAW_LINE:
		g_OperationType = otDrawLine;
		setRubberMode(rmLine);
		setCursor(csArrow);
		break;
	case ID_2D_DRAW_POLYLINE:
		g_OperationType = otDrawPolyline;
		setRubberMode(rmPolyline);
		setCursor(csCross);
		break;
	case ID_2D_DRAW_POLYGON:
		g_OperationType = otDrawPolygon;
		setRubberMode(rmPolygon);
		setCursor(csCross);
		break;

	}
}

///处理按键消息
void handleKeyMessage(int key)
{
	switch (key)
	{
	case VK_UP: // 上一行，上光标			
	case VK_DOWN:
	case VK_LEFT:
	case VK_RIGHT:
	{
		//refreshWindow();
	}
	}
}

Geometry* createGeometry(OperationType operationType, vector<PixelPoint>& pts);

///处理鼠标消息
void handleMouseMessage(int message, int x, int y, int det)
{
	DPtToLPt(x, y, x, y);//窗口设备坐标转为窗口逻辑坐标

	switch (message)
	{
		case WM_LBUTTONDOWN:
		case WM_MOUSEMOVE:
		case WM_MOUSEWHEEL:
		{
			//refreshWindow();
		}
		break;
		case WM_LBUTTONUP:
		case WM_RBUTTONUP:
		{
			if (getRubberMode() == rmNone) return ;//非橡皮线模式，退出

			int c = getRubberPointCount();
			if (c < 2) return;//橡皮线顶点数<2 ,不能生成有效图形，退出
			

			//橡皮线操作结束时才会创建图形对象，以下判断橡皮线操作是否结束
			switch (g_OperationType)
			{
			case otDrawLine:
			case otDrawCircle:
			case otDrawRectangle:
			case otDrawRectangleOutline:
			case otDrawEllipse:
				if (message == WM_RBUTTONUP)return;//鼠标右键弹起是Polygon或Polyline模式结束标志
				break;
			case otDrawPolyline:
			case otDrawPolygon:
			case otDrawPolygonOutline:
				if (message == WM_LBUTTONUP)return;//鼠标左键弹起是Line或Rectange模式结束标志
				break;
			default:
				return;
			}

			vector<PixelPoint> pts(c);//pts为动态数组，数组大小为c
			getRubberPoints(pts.data());//pts保存橡皮线顶点集合

			//橡皮线操作结束，根据橡皮线顶点生成图形
			Geometry* pGeometry = createGeometry(g_OperationType, pts);
			if (pGeometry)
			{
				g_pLayer->addGeometry(pGeometry);
				refreshWindow();
			}
		}
		break;
	}
}


void renderLayer(Layer* pLayer);
void display()
{
	setYUp(true);//y轴向上
	setOrig(0, getWindowHeight());// 原点为窗口左下角

	////绘制矩形
	//int cx = getWindowWidth() / 2;//矩形中心x坐标
	//int cy = getWindowHeight() / 2;//矩形中心y坐标
	//int gap = 200;//矩形边界到矩形中心的距离

	//drawLine(cx - gap, cy - gap, cx + gap, cy - gap);
	//drawLine(cx + gap, cy - gap, cx + gap, cy + gap);
	//drawLine(cx + gap, cy + gap, cx - gap, cy + gap);
	//drawLine(cx - gap, cy + gap, cx - gap, cy - gap);

	renderLayer(g_pLayer);
}

///根据操作类型operationType和顶点集合pts创建合适的图形对象
Geometry* createGeometry(OperationType operationType, vector<PixelPoint>& pts)
{
	int count = pts.size();
	if (count < 2) return NULL;

	PixelPoint* pData = pts.data();

	///不同操作类型可以生成同一类型的图形，比如Rectange模式生成的图形也是多边形
	switch (operationType)
	{
	case otDrawLine:
		return GeometryFactory::createPolylineGeometry(pData, count );
	case otDrawRectangle:
		return GeometryFactory::creatRectangleGeometry(pData, count);
	case otDrawRectangleOutline:
		return GeometryFactory::creatRectangleOutlineGeometry(pData, count);
	case otDrawPolyline:
		return GeometryFactory::createPolylineGeometry(pData, count);
	case otDrawPolygon:
		return GeometryFactory::createPolygonGeometry(pData, count);
	case otDrawPolygonOutline:
		return GeometryFactory::createPolygonOutlineGeometry(pData, count);
	case otDrawCircle:
		return GeometryFactory::createCircleGeometry(pData, count);
	case otDrawEllipse:
		return GeometryFactory::createEllipseGeometry(pData, count);
	}
	return NULL;
}

///绘制几何图形
void renderGeometry(Geometry* pGeometryDef)
{
	switch (pGeometryDef->getGeomType())
	{
	case gtPolyline:
	{
		PolylineGeometry* pGeometry = (PolylineGeometry*)pGeometryDef;//转化为实际图形类型
		const vector<Point2D>& pts = pGeometry->getPts();//获得图形顶点集合
		for (int i = 0, ptsCount = pts.size(); i < ptsCount - 1; ++i)
		{
			drawLine(pts[i].x, pts[i].y, pts[(i + 1)].x, pts[(i + 1)].y);
		}
	}
	break;
	case gtPolygon:
	{
		PolygonGeometry* pGeometry = (PolygonGeometry*)pGeometryDef;//转化为实际图形类型
		const vector<Point2D>& pts = pGeometry->getPts();//获得图形顶点集合
		size_t ptsCount = pts.size();
		vector <PixelPoint> _pts(ptsCount);//drawPolygon函数参数是PixelPoint数组，_pts用于接收Point2D转化的PixelPoint数组
		for (int i = 0; i < ptsCount; ++i)
		{
			_pts[i].x = pts[i].x;
			_pts[i].y = pts[i].y;
		}
		drawPolygon(_pts.data(), ptsCount);
	}
	break;
	}
}

void renderLayer(Layer* pLayer)
{
	setPenColor(pLayer->layerColor);//根据图层颜色设置画笔
	for (int i = 0, size = pLayer->getGeometryCount(); i < size; ++i)
	{
		renderGeometry((*pLayer)[i]);
	}
}

#pragma region less-used 

///处理窗口大小变化消息
void sized(int cx, int cy)
{

}

///初始化
void initialize()
{
	g_pLayer = new Layer();
}

///销毁窗口时做清理工作
void destroy()
{
	delete g_pLayer;
}

#pragma endregion

#pragma region handleMessage

///所有消息的入口点
LRESULT handleMessage(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	switch (message)
	{
	case WM_COMMAND://菜单消息
	{
		int menuID = LOWORD(wParam);
		handleMenuMessage(menuID);
		return FALSE;
	}
	case WM_PAINT://绘制消息
		display();
		return FALSE;
	case WM_CREATE:
		init((unsigned)hWnd);
		initialize();
		return TRUE;
	case WM_DESTROY:
		destroy();
		PostQuitMessage(0);
		return TRUE;
	case WM_KEYDOWN://按键消息
	case WM_SYSKEYDOWN:
	{
		int key = wParam;//获得按键代码
		handleKeyMessage(key);
		return FALSE;
	}
	case WM_MOUSEMOVE://鼠标移动消息
	case WM_LBUTTONDOWN://鼠标左键按下消息	
	case WM_LBUTTONUP://鼠标左键弹起消息
	case WM_RBUTTONUP://鼠标右键弹起消息
	case WM_RBUTTONDOWN://鼠标右键按下消息
	case WM_LBUTTONDBLCLK://鼠标双击消息
	case WM_MOUSEWHEEL://鼠标滚轮消息
	{
		int x = LOWORD(lParam);
		int y = HIWORD(lParam);
		int det = message == WM_MOUSEWHEEL ? (short)HIWORD(wParam) : 0;
		handleMouseMessage(message, x, y, det);
		return FALSE;
	}
	case WM_SIZE://窗口大小变化消息
	{
		UINT cx = LOWORD(lParam);
		UINT cy = HIWORD(lParam);
		sized(cx, cy);
		return TRUE;
	}
	default:
		return DefWindowProc(hWnd, message, wParam, lParam);
	}
}

#pragma endregion