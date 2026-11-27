#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iterator>
#include <chrono>
#include <random>
#include <stdexcept>
#include <windows.h>

using namespace std;

const string WORDS_FILE = "words.dat";
const string KEY = "hangman";
const size_t MAX_ERRORS = 6;

u32string decodeUtf8(const string& text)
{
	u32string result;
	size_t i = 0;

	while (i < text.size())
	{
		unsigned char c = static_cast<unsigned char>(text[i]);
		char32_t code = 0;
		size_t extra = 0;

		if (c < 0x80)
		{
			code = c;
		}
		else if ((c >> 5) == 0x6)
		{
			code = c & 0x1F;
			extra = 1;
		}
		else if ((c >> 4) == 0xE)
		{
			code = c & 0x0F;
			extra = 2;
		}
		else if ((c >> 3) == 0x1E)
		{
			code = c & 0x07;
			extra = 3;
		}
		else
		{
			i++;
			continue;
		}

		if (i + extra >= text.size())
		{
			break;
		}

		for (size_t k = 1; k <= extra; k++)
		{
			code = (code << 6) | (static_cast<unsigned char>(text[i + k]) & 0x3F);
		}

		result.push_back(code);
		i += extra + 1;
	}

	return result;
}

string encodeUtf8(char32_t code)
{
	string result;

	if (code < 0x80)
	{
		result += static_cast<char>(code);
	}
	else if (code < 0x800)
	{
		result += static_cast<char>(0xC0 | (code >> 6));
		result += static_cast<char>(0x80 | (code & 0x3F));
	}
	else if (code < 0x10000)
	{
		result += static_cast<char>(0xE0 | (code >> 12));
		result += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
		result += static_cast<char>(0x80 | (code & 0x3F));
	}
	else
	{
		result += static_cast<char>(0xF0 | (code >> 18));
		result += static_cast<char>(0x80 | ((code >> 12) & 0x3F));
		result += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
		result += static_cast<char>(0x80 | (code & 0x3F));
	}

	return result;
}

string encodeUtf8(const u32string& text)
{
	string result;

	for (char32_t code : text)
	{
		result += encodeUtf8(code);
	}

	return result;
}

char32_t toLower(char32_t c)
{
	if (c >= 0x0410 && c <= 0x042F)
	{
		return c + 0x20;
	}

	if (c >= 0x0400 && c <= 0x040F)
	{
		return c + 0x50;
	}

	if (c == 0x0490)
	{
		return 0x0491;
	}

	return c;
}

char32_t toUpper(char32_t c)
{
	if (c >= 0x0430 && c <= 0x044F)
	{
		return c - 0x20;
	}

	if (c >= 0x0450 && c <= 0x045F)
	{
		return c - 0x50;
	}

	if (c == 0x0491)
	{
		return 0x0490;
	}

	return c;
}

bool isLetter(char32_t c)
{
	if (c >= 0x0430 && c <= 0x044F)
	{
		return c != 0x044A && c != 0x044B && c != 0x044D;
	}

	return c == 0x0454 || c == 0x0456 || c == 0x0457 || c == 0x0491;
}

bool contains(const u32string& text, char32_t letter)
{
	return text.find(letter) != u32string::npos;
}

u32string capitalize(u32string word)
{
	word[0] = toUpper(word[0]);
	return word;
}

string xorCipher(const string& data, const string& key)
{
	string result = data;

	for (size_t i = 0; i < result.size(); i++)
	{
		result[i] = static_cast<char>(result[i] ^ key[i % key.size()]);
	}

	return result;
}

bool fileExists(const string& fileName)
{
	ifstream file(fileName, ios::binary);
	return file.is_open();
}

void createWordsFile(const string& fileName)
{
	const vector<string> words = {
		"шибениця", "програма", "компілятор", "клавіатура", "монітор",
		"алгоритм", "змінна", "функція", "покажчик", "масив",
		"рядок", "бібліотека", "виняток", "наслідування", "поліморфізм",
		"інкапсуляція", "шаблон", "контейнер", "ітератор", "конструктор",
		"деструктор", "потік", "лямбда", "парасолька", "вертоліт",
		"ліхтарик", "ромашка", "павутиння", "гітара", "рюкзак",
		"ведмідь", "їжак", "ґанок", "єнот"
	};

	string text;

	for (const string& word : words)
	{
		text += word + "\n";
	}

	string encrypted = xorCipher(text, KEY);

	ofstream file(fileName, ios::binary);
	if (!file.is_open())
	{
		throw runtime_error("Не вдалося створити файл " + fileName);
	}

	file.write(encrypted.data(), static_cast<streamsize>(encrypted.size()));
}

bool parseWord(const string& line, u32string& word)
{
	u32string text = decodeUtf8(line);

	while (!text.empty() && text.back() <= 32)
	{
		text.pop_back();
	}

	size_t start = 0;

	while (start < text.size() && text[start] <= 32)
	{
		start++;
	}

	word.clear();

	for (size_t i = start; i < text.size(); i++)
	{
		char32_t letter = toLower(text[i]);

		if (!isLetter(letter))
		{
			return false;
		}

		word.push_back(letter);
	}

	return word.size() >= 3;
}

vector<u32string> loadWords(const string& fileName)
{
	ifstream file(fileName, ios::binary);
	if (!file.is_open())
	{
		throw runtime_error("Не вдалося відкрити файл " + fileName);
	}

	string encrypted((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
	string text = xorCipher(encrypted, KEY);

	vector<u32string> words;
	istringstream stream(text);
	string line;

	while (getline(stream, line))
	{
		u32string word;

		if (parseWord(line, word))
		{
			words.push_back(word);
		}
	}

	return words;
}

bool isGuessed(const u32string& word, const u32string& known)
{
	for (char32_t letter : word)
	{
		if (!contains(known, letter))
		{
			return false;
		}
	}

	return true;
}

string maskedWord(const u32string& word, const u32string& known)
{
	string result;

	for (size_t i = 0; i < word.size(); i++)
	{
		if (i > 0)
		{
			result += " ";
		}

		if (contains(known, word[i]))
		{
			bool edge = (i == 0 || i == word.size() - 1);
			result += encodeUtf8(edge ? toUpper(word[i]) : word[i]);
		}
		else
		{
			result += "_";
		}
	}

	return result;
}

string joinLetters(const u32string& letters)
{
	string result;

	for (size_t i = 0; i < letters.size(); i++)
	{
		if (i > 0)
		{
			result += ", ";
		}

		result += encodeUtf8(letters[i]);
	}

	return result;
}

void drawGallows(size_t errors)
{
	char head = errors >= 1 ? 'O' : ' ';
	char body = errors >= 2 ? '|' : ' ';
	char leftArm = errors >= 3 ? '/' : ' ';
	char rightArm = errors >= 4 ? '\\' : ' ';
	char leftLeg = errors >= 5 ? '/' : ' ';
	char rightLeg = errors >= 6 ? '\\' : ' ';

	cout << "  +---+" << endl;
	cout << "  |   |" << endl;
	cout << "  " << head << "   |" << endl;
	cout << " " << leftArm << body << rightArm << "  |" << endl;
	cout << " " << leftLeg << " " << rightLeg << "  |" << endl;
	cout << "      |" << endl;
	cout << "=========" << endl;
}

bool readLetter(char32_t& letter)
{
	while (true)
	{
		cout << "Літера: ";

		string line;

		if (!getline(cin, line))
		{
			return false;
		}

		u32string input;

		for (char32_t symbol : decodeUtf8(line))
		{
			if (symbol > 32)
			{
				input.push_back(toLower(symbol));
			}
		}

		if (input.size() != 1 || !isLetter(input[0]))
		{
			cout << "Введіть одну українську літеру" << endl;
			continue;
		}

		letter = input[0];
		return true;
	}
}

void playGame(const vector<u32string>& words)
{
	mt19937 generator(static_cast<unsigned int>(chrono::system_clock::now().time_since_epoch().count()));
	uniform_int_distribution<size_t> distribution(0, words.size() - 1);
	const u32string& word = words[distribution(generator)];

	u32string known;
	known.push_back(word.front());

	if (word.back() != word.front())
	{
		known.push_back(word.back());
	}

	u32string typed;
	u32string wrong;
	bool interrupted = false;

	auto start = chrono::steady_clock::now();

	while (wrong.size() < MAX_ERRORS && !isGuessed(word, known))
	{
		cout << endl;
		drawGallows(wrong.size());
		cout << endl;
		cout << "Слово: " << maskedWord(word, known) << endl;
		cout << "Помилки (" << wrong.size() << "): " << joinLetters(wrong) << endl;

		char32_t letter = 0;

		if (!readLetter(letter))
		{
			interrupted = true;
			break;
		}

		if (contains(known, letter))
		{
			cout << "Ця літера вже використана" << endl;
			continue;
		}

		known.push_back(letter);
		typed.push_back(letter);

		if (!contains(word, letter))
		{
			wrong.push_back(letter);
		}
	}

	auto finish = chrono::steady_clock::now();
	long long seconds = chrono::duration_cast<chrono::seconds>(finish - start).count();

	cout << endl;
	drawGallows(wrong.size());
	cout << endl;

	if (interrupted)
	{
		cout << "Гру перервано" << endl;
	}
	else if (wrong.size() >= MAX_ERRORS)
	{
		cout << "Той хто відгадував програв — загадане слово " << encodeUtf8(capitalize(word)) << endl;
	}
	else
	{
		cout << "Вітаю! Ви відгадали слово " << encodeUtf8(capitalize(word)) << endl;
	}

	cout << endl;
	cout << "=== Статистика гри ===" << endl;
	cout << "Час: " << seconds / 60 << " хв " << seconds % 60 << " с" << endl;
	cout << "Кількість спроб: " << typed.size() << endl;
	cout << "Шукане слово: " << encodeUtf8(capitalize(word)) << endl;
	cout << "Літери гравця: " << joinLetters(typed) << endl;
}

int main()
{
	SetConsoleCP(CP_UTF8);
	SetConsoleOutputCP(CP_UTF8);

	try
	{
		if (!fileExists(WORDS_FILE))
		{
			createWordsFile(WORDS_FILE);
		}

		vector<u32string> words = loadWords(WORDS_FILE);

		if (words.empty())
		{
			throw runtime_error("У файлі немає жодного коректного слова");
		}

		playGame(words);
	}
	catch (const exception& e)
	{
		cout << "Помилка: " << e.what() << endl;
	}

	return 0;
}