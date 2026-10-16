#ifndef __TEXTURE_MANAGER_H__
#define __TEXTURE_MANAGER_H__

class TextureManager {
    private:
	TextureManager(const TextureManager &) = delete;
	TextureManager &operator=(const TextureManager &) = delete;
	bool connection_active();

    public:
	TextureManager();

	~TextureManager();
};

#endif //__TEXTURE_MANAGER_H__