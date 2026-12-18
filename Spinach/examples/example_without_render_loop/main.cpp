//image processing example
#include <iostream>
#include <cstdlib>

#include <spn_canvas.h>
#include <spn_core.h>
#include <spn_image.h>
#include <spn_profiler.h>
#include "imageproc/imageproc.h"
#include "spn_image_affine_transformer.h"
#include "spn_affine_transform.h"
#define TORADIANS(x)	((x)*0.0174532925f)
#define TODEGREES(x)	((x)*57.295779513f)


struct vec2
{
	float x;
	float y;
};

void TurtleGraphicsDemo(spn::Canvas* canvas) {
	int midx = canvas->GetWidth() / 2;
	int midy = canvas->GetHeight() / 2;
	
	canvas->TurnTo(0);
	
	for (int i = 0; i < 7; i++) {
		canvas->MoveTo(midx, midy);
		canvas->Forward(100, true);
		canvas->TurnCCW(0.523599);
	}
}

void Sierpinski(spn::Canvas* canvas, vec2 points[3], int iterations) {
	spn::ProfilerScope scope(1003);
	vec2 p;
	vec2 q;
	vec2 u, v;
	u.x = points[1].x - points[0].x;
	u.y = points[1].y - points[0].y;
	v.x = points[2].x - points[0].x;
	v.y = points[2].y - points[0].y;
	p.x = points[0].x + 0.5 * (u.x + v.x);
	p.y = points[0].y + 0.5 * (u.y + v.y);

	int count = iterations;
	while (--count > 0) {
		int r = rand() % 3;
		q.x = p.x + (points[r].x - p.x) * 0.5;
		q.y = p.y + (points[r].y - p.y) * 0.5;
		canvas->SetPixel(q.x, q.y, 255, 0 , 0);
		p = q;
	}
}

spn::Image* TransformImage(
	spn::Image* img, 
	float tx, float ty,
	float angle, float scaleFactor,
	spn::Vec2d<float>& origin,
	spn::SamplingMethod samplingMethod) { 
	
	spn::AffineTransform<float> trans;
	trans.Translate(tx, ty);
	
	spn::AffineTransform<float> rot;
	rot.Rotate(TORADIANS(angle));
	
	spn::AffineTransform<float> scale;
	scale.Scale(scaleFactor, scaleFactor);

	spn::AffineTransform<float> xform;
	xform = trans;
	xform.PostMultiply(rot);
	xform.PostMultiply(scale);

	spn::Image* destImage =
		spn::ImageAffineTransformer::MakeDestinationImage(
			img, origin, xform);
	spn::ImageAffineTransformer::Transform(
		img,
		destImage,
		origin,
		xform,
		samplingMethod);
	return destImage;
}


spn::Image* HorizontallyShearImage(
	spn::Image* img,
	float shx,
	spn::Vec2d<float>& origin,
	spn::SamplingMethod samplingMethod) {

	spn::AffineTransform<float> xform;
	xform.HorizontalShear(shx);

	spn::Image* destImage =
		spn::ImageAffineTransformer::MakeDestinationImage(
			img, origin, xform);
	spn::ImageAffineTransformer::Transform(
		img,
		destImage,
		origin,
		xform,
		samplingMethod);
	return destImage;
}

spn::Image* VerticallyShearImage(
	spn::Image* img,
	float shy,
	spn::Vec2d<float>& origin,
	spn::SamplingMethod samplingMethod) {

	spn::AffineTransform<float> xform;
	xform.VerticalShear(shy);

	spn::Image* destImage =
		spn::ImageAffineTransformer::MakeDestinationImage(
			img, origin, xform);
	spn::ImageAffineTransformer::Transform(
		img,
		destImage,
		origin,
		xform,
		samplingMethod);
	return destImage;
}

int testcaseShearing(int argc, char* argv[])
{
	spn::Image img;
	img.CreateFromPpmRaw("../examples/res_for_examples/Girl_with_a_Pearl_Earring_Gold_Frame.ppm");

	spn::Vec2d<float> origin1;
	spn::Vec2d<float> origin2;
	spn::Vec2d<float> origin3;
	spn::Vec2d<float> origin4;
	/*spn::Image* xformedImage = TransformImage(&img,
											50, 50,
											20,
											1.5,
											origin,
										spn::SamplingMethod::BLERP);*/
	spn::Image* hsiLeft = HorizontallyShearImage(&img,
		0.1,
		origin1,
		spn::SamplingMethod::BLERP);

	spn::Image* hsiRight = HorizontallyShearImage(&img,
		-0.1,
		origin2,
		spn::SamplingMethod::BLERP);

	spn::Image* vsiDown = VerticallyShearImage(&img,
		0.1,
		origin3,
		spn::SamplingMethod::BLERP);

	spn::Image* vsiUp = VerticallyShearImage(&img,
		-0.1,
		origin4,
		spn::SamplingMethod::BLERP);

	spn::SpinachCore sc;
	if (!sc.Init(1024, 760, "../res/")) {
		return 1;
	}
	spn::Canvas* canvas = sc.GetCanvas();
	canvas->Clear();

	//1. original
	canvas->DrawImage(&img, 150, 50);
	sc.RenderCanvas();

	//wait and clear
	sc.WaitForEvents();
	canvas->Clear();
	sc.RenderCanvas();

	//2. sheared left horiz
	canvas->DrawImage(hsiLeft, 150 + origin1.x, 50 + origin1.y);
	sc.RenderCanvas();

	//wait and clear
	sc.WaitForEvents();
	canvas->Clear();
	sc.RenderCanvas();

	//3. sheared right horiz
	canvas->DrawImage(hsiRight, 150 + origin2.x, 50 + origin2.y);
	sc.RenderCanvas();

	//wait and clear
	sc.WaitForEvents();
	canvas->Clear();
	sc.RenderCanvas();

	//5. sheared down vert
	canvas->DrawImage(vsiDown, 150 + origin3.x, 50 + origin2.y);
	sc.RenderCanvas();


	//wait and clear
	sc.WaitForEvents();
	canvas->Clear();
	sc.RenderCanvas();

	//4. sheared up vert
	canvas->DrawImage(vsiUp, 150 + origin4.x, 50 + origin1.y);
	sc.RenderCanvas();

	sc.WaitForEvents();

	delete hsiLeft;
	delete hsiRight;
	delete vsiDown;
	delete vsiUp;

	return 0;
}

int testcaseSRT(int argc, char* argv[])
{
	spn::Image img;
	img.CreateFromPpmRaw("../examples/res_for_examples/Girl_with_a_Pearl_Earring_Gold_Frame.ppm");
	
	spn::Vec2d<float> origin;
	spn::Image* xformedImage = TransformImage(&img, 
											50, 50, 
											20, 
											1.5, 
											origin, 
										spn::SamplingMethod::BLERP);

	spn::SpinachCore sc;
	if (!sc.Init(1024, 760, "../res/")) {
		return 1;
	}
	spn::Canvas* canvas = sc.GetCanvas();
	canvas->Clear();
	canvas->EnableAlphaBlending(true);
	canvas->DrawImage(&img, 150, 50);
	sc.RenderCanvas();
	sc.WaitForEvents();
	canvas->EnableAlphaBlending(false);

	canvas->Clear();
	canvas->EnableAlphaBlending(true);
	canvas->DrawImage(&img, 150, 50);
	canvas->DrawImage(xformedImage, 150 + origin.x, 50 + origin.y);
	sc.RenderCanvas();
	sc.WaitForEvents();
	canvas->EnableAlphaBlending(false);
	delete xformedImage;
	return 0;
}

int testImageScale1()
{
	spn::Image img;
	img.CreateFromPpmRaw("../examples/res_for_examples/lena.ppm");

	spn::Image* downscaledImage = new spn::Image(128, 128);
	img.Scale(spn::NEAREST, downscaledImage);

	spn::Image* upscaledImage = new spn::Image(
		static_cast<float>(img.GetCanvas()->GetWidth()) * 1.5,
		static_cast<float>(img.GetCanvas()->GetHeight()) * 1.5);
	img.Scale(spn::BLERP, upscaledImage);
	
	

	spn::SpinachCore sc;
	if (!sc.Init(640, 480, "../res/")) {
		return 1;
	}

	spn::Canvas* canvas = sc.GetCanvas();


	canvas->Clear();
	canvas->EnableAlphaBlending(true);
	canvas->DrawImage(&img, 10, 10);
	canvas->DrawCString("img", 100, 400);
	canvas->DrawCString("Click for next", 100, 400 - 40);
	sc.RenderCanvas();
	sc.WaitForEvents();
	canvas->EnableAlphaBlending(false);

	canvas->Clear();
	canvas->EnableAlphaBlending(true);
	canvas->DrawImage(upscaledImage, 10, 10);
	canvas->DrawCString("upscaledImage", 100, 400);
	canvas->DrawCString("Click for next", 100, 400 - 40);
	sc.RenderCanvas();
	sc.WaitForEvents();
	canvas->EnableAlphaBlending(false);

	canvas->Clear();
	canvas->EnableAlphaBlending(true);
	canvas->DrawImage(downscaledImage, 10, 10);
	canvas->DrawCString("downscaledImage", 100, 400);
	canvas->DrawCString("Click for next", 100, 400 - 40);
	sc.RenderCanvas();
	sc.WaitForEvents();
	canvas->EnableAlphaBlending(false);


	delete downscaledImage;
	delete upscaledImage;
	return 0;
}

int main(int argc, char* argv[])
{
	spn::Image img;


	img.CreateFromPng("../examples/res_for_examples/road.png"); //path relative to the build folder
	spn::Image* sepiaImage = img.Clone();
	spn::Image* halfToneImage = img.Clone();
	std::cout << sepiaImage->GetCanvas()->GetWidth() << " " 
		<< sepiaImage->GetCanvas()->GetHeight() << "\n";
	

	//Begin, End Paradigm
	auto& profiler = spn::Profiler::GetInstance();
	profiler.SetMillisAsTimeUnit();
	profiler.Begin(1001);   // tag = 1001
	ApplySepiaFilter(sepiaImage);
	ApplyHalfToning(halfToneImage);
	profiler.End();
	

	profiler.Begin(1002);
	spn::Image svgImg;
	svgImg.CreateFromSvg("../examples/res_for_examples/NAND_ANSI.svg", 100); 
	profiler.End();

	spn::SpinachCore sc;
	if (!sc.Init(640, 480, "../res/")) {
		return 1;
	}
	
	spn::Canvas* canvas = sc.GetCanvas();



	float minx = 30;
	float miny = 30;
	float maxx = canvas->GetWidth() / 2 - 30;
	float maxy = maxx;
	vec2 points[3];
	points[0].x = minx;
	points[0].y = maxy;
	points[1].x = maxx;
	points[1].y = maxy;
	points[2].x = (minx + maxy) / 2;
	points[2].y = miny;
	canvas->Clear();
	canvas->EnableAlphaBlending(false);
	canvas->SetClearColor(0, 0, 0);

	TurtleGraphicsDemo(canvas);
	canvas->DrawCString("Click for next", 100, 100);
	sc.RenderCanvas();
	sc.WaitForEvents();

	canvas->Clear();
	Sierpinski(canvas, points, 4000);

	canvas->DrawCString("Click for next", 100, 100);
	sc.RenderCanvas();
	sc.WaitForEvents();

	canvas->SetClearColor(255, 255, 255);
	canvas->Clear();
	canvas->SetPrimaryColor(0, 0, 128);
	canvas->EnableAlphaBlending(true);//needed for rendering images with transparency whether loaded from png or svg.
	canvas->DrawImage(&svgImg, 10, 10);
	canvas->DrawCString("NAN gate rendered from svg", 100, 150);
	canvas->DrawCString("Click for next", 100, 100);
	sc.RenderCanvas();
	sc.WaitForEvents();
	
	canvas->EnableAlphaBlending(false);
	canvas->Clear();
	canvas->SetPrimaryColor(0, 255, 0);
	canvas->DrawImage(&img,0,0);
	canvas->DrawCString("base image", 100, 400);
	canvas->DrawCString("Click for next", 100, 400-40);
	sc.RenderCanvas();
	sc.WaitForEvents();
	
	canvas->Clear();
	canvas->DrawImage(sepiaImage,0,0);
	canvas->DrawCString("after applying sepia filter", 100, 400);
	canvas->DrawCString("Click to exit", 100, 400-40);
	sc.RenderCanvas();
	sc.WaitForEvents();

	canvas->Clear();
	canvas->DrawImage(halfToneImage, 0, 0);
	canvas->DrawCString("after applying halftoning", 100, 400);
	canvas->DrawCString("Click to exit", 100, 400 - 40);
	sc.RenderCanvas();
	sc.WaitForEvents();
	//halfToneImage->SaveAsPng("hf");


	delete halfToneImage;
	delete sepiaImage;
	profiler.Print();
	return 0;
}