#include "Animation.hpp"

void AnimatedSprite::LoadGif(const char* filePath, int delay) {
    frameDelay = delay;
    animImage = LoadImageAnim(filePath, &totalFrames);
    texture = LoadTextureFromImage(animImage);
    SetTextureFilter(texture, TEXTURE_FILTER_POINT);
    currentFrame = 0;
    frameDelayCounter = 0;
    isFinished = false;
}

void AnimatedSprite::BakeFrameTextures() {
    UnloadBakedFrames();

    if (animImage.data == nullptr || animImage.width <= 0 || animImage.height <= 0 || totalFrames <= 1) {
        return;
    }

    int frameHeight = animImage.height;
    // Raylib LoadImageAnim stacks frames vertically as (frameHeight * totalFrames) in RGBA8.
    // If your loader already packed frames into contiguous per-frame buffers, this still matches
    // when frameSizeInBytes == width * height * 4.
    size_t frameBytes = (size_t)animImage.width * (size_t)frameHeight * 4;
    size_t totalBytes = (size_t)GetPixelDataSize(animImage.width, animImage.height * totalFrames, animImage.format);

    frameTextures.reserve((size_t)totalFrames);

    for (int i = 0; i < totalFrames; i++) {
        Image frameImg = { 0 };
        frameImg.width = animImage.width;
        frameImg.height = frameHeight;
        frameImg.mipmaps = 1;
        frameImg.format = animImage.format;

        size_t offset = frameBytes * (size_t)i;
        if (animImage.format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 && totalBytes >= offset + frameBytes) {
            frameImg.data = ((unsigned char*)animImage.data) + offset;
            Texture2D tex = LoadTextureFromImage(frameImg);
            SetTextureFilter(tex, TEXTURE_FILTER_POINT);
            frameTextures.push_back(tex);
            frameImg.data = nullptr; // Do not let UnloadImage free animImage's buffer
        } else {
            Image fullView = animImage;
            fullView.height = frameHeight * totalFrames;
            Image copy = ImageCopy(fullView);
            Rectangle crop = { 0.0f, (float)(i * frameHeight), (float)animImage.width, (float)frameHeight };
            ImageCrop(&copy, crop);
            Texture2D tex = LoadTextureFromImage(copy);
            SetTextureFilter(tex, TEXTURE_FILTER_POINT);
            frameTextures.push_back(tex);
            UnloadImage(copy);
        }
    }

    bakedFrames = !frameTextures.empty();
}

void AnimatedSprite::UnloadBakedFrames() {
    for (Texture2D& tex : frameTextures) {
        if (tex.id > 0) {
            UnloadTexture(tex);
            tex = { 0 };
        }
    }
    frameTextures.clear();
    bakedFrames = false;
}

void AnimatedSprite::DrawFrame(Vector2 position, float targetWidth, int frameIndex, Color tint, bool flipX) const {
    const Texture2D* texToDraw = &texture;
    if (bakedFrames && !frameTextures.empty()) {
        int clamped = std::clamp(frameIndex, 0, (int)frameTextures.size() - 1);
        texToDraw = &frameTextures[(size_t)clamped];
    }

    if (texToDraw->id <= 0 || texToDraw->width <= 0 || texToDraw->height <= 0) {
        return;
    }

    float w = targetWidth;
    float h = w * ((float)texToDraw->height / (float)texToDraw->width);
    Rectangle src = {
        0.0f,
        0.0f,
        flipX ? -(float)texToDraw->width : (float)texToDraw->width,
        (float)texToDraw->height
    };
    Rectangle dst = { position.x - w * 0.5f, position.y - h * 0.5f, w, h };
    DrawTexturePro(*texToDraw, src, dst, Vector2{ 0.0f, 0.0f }, 0.0f, tint);
}

void AnimatedSprite::Update() {
    if (totalFrames <= 1 || (isOneShot && isFinished)) return;

    frameDelayCounter++;
    if (frameDelayCounter >= frameDelay) {
        frameDelayCounter = 0;
        currentFrame++;

        if (currentFrame >= totalFrames) {
            if (isOneShot) {
                currentFrame = totalFrames - 1; // Hold last frame
                isFinished = true;
            } else {
                currentFrame = 0; // Loop animation
            }
        }

        // Update GPU texture buffer with current frame offset
        unsigned int nextFrameOffset = animImage.width * animImage.height * 4 * currentFrame;
        UpdateTexture(texture, ((unsigned char*)animImage.data) + nextFrameOffset);
    }
}

// In Animation.cpp:
void AnimatedSprite::Draw(Vector2 centerPos, float targetWidth, Color tint, bool flipHorizontal) {
    float aspectRatio = (float)texture.height / (float)texture.width;
    float targetHeight = targetWidth * aspectRatio;

    // A negative width in srcRec flips the texture horizontally!
    float srcWidth = flipHorizontal ? -(float)texture.width : (float)texture.width;

    Rectangle srcRec = { 0.0f, 0.0f, srcWidth, (float)texture.height };
    Rectangle destRec = {
        centerPos.x - (targetWidth / 2.0f),
        centerPos.y - (targetHeight / 2.0f),
        targetWidth,
        targetHeight
    };

    DrawTexturePro(texture, srcRec, destRec, Vector2{ 0.0f, 0.0f }, 0.0f, tint);
}

void AnimatedSprite::Reset() {
    currentFrame = 0;
    frameDelayCounter = 0;
    isFinished = false;
    if (animImage.data != nullptr && texture.id > 0) {
        UpdateTexture(texture, animImage.data);
    }
}

void AnimatedSprite::Unload() {
    UnloadTexture(texture);
    UnloadImage(animImage);
}