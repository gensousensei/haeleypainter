#ifndef EX_IMAGEFUNC_H
#define EX_IMAGEFUNC_H

#include <QImage>
#include <image/tileimage.h>
class Ex_Imagefunc {
public:
    static TileImage Raw8fromQImage(const QImage& src, bool parallel = true);
    static QImage Raw8toQImageTileBound(const TileImage& src, QRect tile_bound = QRect());

    static TileImage32 Pixel32fromQImage(const QImage &src, bool parallel = true);
    static QImage Pixel32toQImageTileBound(const TileImage32 &src, QRect tile_bound= QRect());


    static void convertRaw8ToFilter12(const TileImage &src, TileImage &dst, bool parallel = true);
    static void convertFilter12ToRaw8(const TileImage &src, TileImage &dst, bool parallel = true);
    static void convertFilter12ToComp15(const TileImage &src, TileImage &dst, bool parallel = true);
    static void convertComp15ToFilter12(const TileImage &src, TileImage &dst, bool parallel = true);
    static void convertRaw8ToComp15(const TileImage &src, TileImage &dst, bool parallel = true);
    static void convertComp15ToRaw8(const TileImage &src, TileImage &dst, bool parallel = true);

    static void convertTileImage32ToRaw8(const TileImage32 &src, TileImage &dst, bool parallel = true);
    static void convertRaw8ToTileImage32(const TileImage &src, TileImage32 &dst, bool parallel = true);
private:

};


#endif // EX_IMAGEFUNC_H
