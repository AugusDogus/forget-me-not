# Ship replaceable libraries with just the disc's movie and audio decoders.
set(AWL_FFMPEG_URL https://ffmpeg.org/releases/ffmpeg-9.0.3.tar.xz)
set(AWL_FFMPEG_SHA256 ca9648b3add91f598ae8fecdddc18d8e58adc210efff22fd14a3ed39664aa7da)
set(AWL_FFMPEG_OPTIONS
    --disable-everything --enable-decoder=thp,adpcm_thp,adpcm_dtk
    --disable-autodetect --disable-programs --disable-doc --disable-network
    --disable-avdevice --disable-avformat --disable-avfilter --disable-swscale --disable-swresample
    --disable-pthreads --disable-w32threads --disable-asm --disable-debug --disable-stripping
    --enable-shared --disable-static)
