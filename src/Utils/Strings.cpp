#include "Utils/Strings.h"

std::string Utils::GetFileName(std::string FilePath)
{
	size_t FileNameIndex = FilePath.find_last_of("\\/");

	if (FileNameIndex == std::string::npos)
	{
		std::cerr << "File Name invalide" << std::endl;
	}
	return FilePath.substr(FileNameIndex+1);
}