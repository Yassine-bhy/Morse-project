#ifndef MORSE_CORE_H
#define MORSE_CORE_H

#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <cstdint>
#include <stdexcept>
#include <cmath>
#include <map>
#include <algorithm>
#include <cctype>


struct WavHeader {
    char     riff[4] = {'R', 'I', 'F', 'F'};
    uint32_t overall_size = 0;
    char     wave[4] = {'W', 'A', 'V', 'E'};
    char     fmt[4]  = {'f', 'm', 't', ' '};
    uint32_t fmt_chunk_size = 16;
    uint16_t format_type = 1;
    uint16_t channels = 1;
    uint32_t sample_rate = 44100;
    uint32_t byte_rate = 44100 * 2;
    uint16_t block_align = 2;
    uint16_t bits_per_sample = 16;
    char     data[4] = {'d', 'a', 't', 'a'};
    uint32_t data_size = 0;
};

template <typename T>
struct MorseNode {
    T value;
    bool hasValue; // True if this node is a letter, False if just a path
    
    MorseNode* left;
    MorseNode* right;

    // CONSTRUCTOR:
    MorseNode() : value(' '), hasValue(false), left(0), right(0) {}
    
    // DESTRUCTOR
    ~MorseNode() {
        if (left) delete left;
        if (right) delete right;
    }
};


class MorseContext {
protected:
    MorseNode<char>* root;
    std::map<char, std::string> encodingMap;

public:
    // CONSTRUCTOR
    MorseContext() {
        root = new MorseNode<char>();
        
        // fill the map with data
        buildTree();
    }

    // DESTRUCTOR
    virtual ~MorseContext() {
        if (root) delete root;
    }

    // Function to add a single letter to the map
    void insert(char letter, std::string code) {
        encodingMap[letter] = code;
        MorseNode<char>* current = root;
        
        for (size_t i = 0; i < code.length(); i++) {
            char symbol = code[i];

            if (symbol == '.') {
                // go LEFT.
                if (current->left == 0) { 
                    current->left = new MorseNode<char>(); 
                }
                current = current->left;
            } 
            else if (symbol == '-') {
                // go RIGHT.
                if (current->right == 0) { 
                    current->right = new MorseNode<char>(); 
                }
                // Move our finger to that node
                current = current->right;
            }
        }
        
        // 'current' is now at the destination.
        current->value = letter;
        current->hasValue = true;
    }

    void buildTree() {
        insert('A', ".-"); insert('B', "-..."); insert('C', "-.-.");
        insert('D', "-.."); insert('E', "."); insert('F', "..-.");
        insert('G', "--."); insert('H', "...."); insert('I', "..");
        insert('J', ".---"); insert('K', "-.-"); insert('L', ".-..");
        insert('M', "--"); insert('N', "-."); insert('O', "---");
        insert('P', ".--."); insert('Q', "--.-"); insert('R', ".-.");
        insert('S', "..."); insert('T', "-"); insert('U', "..-");
        insert('V', "...-"); insert('W', ".--"); insert('X', "-..-");
        insert('Y', "-.--"); insert('Z', "--..");
        insert('1', ".----"); insert('2', "..---"); insert('3', "...--");
        insert('4', "....-"); insert('5', "....."); insert('6', "-....");
        insert('7', "--..."); insert('8', "---.."); insert('9', "----.");
        insert('0', "-----");
    }
};

class AudioWriter {
private:
    std::ofstream file;
    uint32_t total_samples = 0;

public:
    AudioWriter(const std::string& filename) {
        file.open(filename, std::ios::binary);
        WavHeader header; // Create empty header
        file.write(reinterpret_cast<char*>(&header), sizeof(WavHeader));
    }

    ~AudioWriter() {
        if (file.is_open()) {
            file.seekp(0);

            WavHeader header;
            header.data_size = total_samples * 2;
            header.overall_size = header.data_size + 36;
            file.write(reinterpret_cast<char*>(&header), sizeof(WavHeader));
            file.close();
        }
    }

    // WRITE A SINE WAVE (BEEP)
    void write_tone(int duration_ms) {
        int samples_to_write = 44100 * duration_ms / 1000;
        
        for (int i = 0; i < samples_to_write; i++) {
            // Amplitude * sin( 2 * PI * Frequency * Time )
            // Frequency = 440Hz
            double angle = 2.0 * 3.14159 * 440.0 * i / 44100.0;
            int16_t sample = static_cast<int16_t>(30000.0 * std::sin(angle));
            
            file.write(reinterpret_cast<char*>(&sample), sizeof(int16_t));
        }
        total_samples += samples_to_write;
    }

    // WRITE SILENCE (0)
    void write_silence(int duration_ms) {
        int samples_to_write = 44100 * duration_ms / 1000;
        int16_t zero = 0;
        
        for (int i = 0; i < samples_to_write; i++) {
            file.write(reinterpret_cast<char*>(&zero), sizeof(int16_t));
        }
        total_samples += samples_to_write;
    }
};


class Encoder : public virtual MorseContext {
public:
    void encode(std::string inputFilename, std::string outputFilename) {
        std::ifstream inFile(inputFilename);
        if (!inFile.is_open()) throw std::runtime_error("Could not open input file.");

        AudioWriter writer(outputFilename);
        
        char letter;
        while (inFile.get(letter)) {
            letter = toupper(letter);

            // SPACES
            if (letter == ' ') {
                std::cout << "Encoding space \n";
                writer.write_silence(700); // 7 units silence for space
                continue;
            }
            
            // HANDLE LETTERS
            if (encodingMap.count(letter)) {
                std::string code = encodingMap[letter];
                std::cout << "Encoding " << letter << " [" << code << "]\n";
                for (char symbol : code) {
                    if (symbol == '.') {
                        writer.write_tone(100);    // Dot (100ms)
                    } else if (symbol == '-') {
                        writer.write_tone(300);    // Dash (300ms)
                    }
                    writer.write_silence(100);     // Gap between symbols
                }
                
                // Gap between letters
                writer.write_silence(200); 
            }
        }
        
        std::cout << "Done! WAV file created: " << outputFilename << "\n";
    }
};


class Decoder : public virtual MorseContext {
private:
    std::vector<int16_t> readWavFile(const std::string& filename) {
        std::ifstream file(filename, std::ios::binary);
        if (!file.is_open()) throw std::runtime_error("Could not open WAV file.");

        file.seekg(44); // Skip 44-byte WAV header

        std::vector<int16_t> audio_data;
        int16_t sample;
        while (file.read(reinterpret_cast<char*>(&sample), sizeof(int16_t))) {
            audio_data.push_back(sample);
        }
        return audio_data;
    }

public:
    void decode(std::string inputFilename, std::string outputFilename) {
        std::vector<int16_t> samples = readWavFile(inputFilename);
        std::ofstream outFile(outputFilename);
        if (!outFile.is_open()) throw std::runtime_error("Could not create output text file.");

        MorseNode<char>* current_node = root;
        std::string current_morse = ""; 
        long current_duration = 0;
        bool in_sound_mode = false;
        int silence_buffer = 0; 
        const int MAX_GAP = 300; // Zero-crossing protection

        std::cout << "--- Decoding Sequence ---" << std::endl;

        for (size_t i = 0; i < samples.size(); i++) {
            int16_t val = std::abs(samples[i]);
            bool is_loud = (val > 4000); 

            if (is_loud) {
                silence_buffer = 0; 
                if (!in_sound_mode) {
                    // [TRANSITION]: SILENCE ENDED -> SOUND STARTED

                    // Check for Space
                    if (current_duration > 20000) {
                        // Before printing Space, did we leave a letter unfinished?
                        if (current_node != root && current_node->hasValue) {
                            outFile << current_node->value;
                            std::cout << "  (" << current_morse << ") -> " << current_node->value << std::endl;
                        }
                        
                        //print the Space
                        outFile << " ";
                        std::cout << " [SPACE] " << std::endl;
                        
                        // Reset for next word
                        current_node = root;
                        current_morse = "";
                    }
                    // Letter Gap
                    else if (current_duration > 6000) {
                        // Letter finished. Print it.
                        if (current_node != root && current_node->hasValue) {
                            outFile << current_node->value;
                            std::cout << "  (" << current_morse << ") -> " << current_node->value << std::endl;
                        }
                        // Reset for next letter
                        current_node = root;
                        current_morse = "";
                    }

                    in_sound_mode = true;
                    current_duration = 0;
                }
            } 
            else { 
                // We are in silence
                if (in_sound_mode) {
                    silence_buffer++;
                    // Only end the sound if it has been quiet for more than MAX_GAP
                    if (silence_buffer > MAX_GAP) {
                        // [TRANSITION]: SOUND ENDED -> SILENCE STARTED
                        long beep_length = current_duration - silence_buffer;

                        if (beep_length < 8000) {
                            // Short Beep -> DOT
                            if (current_node->left) {
                                current_node = current_node->left;
                                current_morse += ".";
                            }
                        } else {
                            // Long Beep -> DASH
                            if (current_node->right) {
                                current_node = current_node->right;
                                current_morse += "-";
                            }
                        }
                        in_sound_mode = false;
                        current_duration = 0;
                    }
                }
            }
            current_duration++;
        }

        // Check if the very last letter is still pending
        if (current_node != root && current_node->hasValue) {
            outFile << current_node->value;
            std::cout << "  (" << current_morse << ") -> " << current_node->value << std::endl;
        }

        std::cout << "Decoding complete. Saved to " << outputFilename << "\n";
    }
};

class MorseSystem : public Encoder, public Decoder {
public:
    MorseSystem() : MorseContext() {}
};

#endif