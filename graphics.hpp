#ifndef GRAPHICS_HPP
#define GRAPHICS_HPP

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "hashtable.hpp"

// Owns the hospital UI and keeps visual layout and rendering out of main().
class HospitalUI
{
public:
    static constexpr int WINDOW_WIDTH  = 1280;
    static constexpr int WINDOW_HEIGHT = 720;

    // Throws std::runtime_error if the font cannot be loaded.
    explicit HospitalUI(const std::string& fontPath = "DejaVuSans.ttf", int startTime = 7)
        : font(loadFont(fontPath)),
          play_button_triangle(10.f, 3),
          play_button({30.f, 30.f}),
        sf_time(font, ""),
          too_many_patients_button({250.f, 46.f}),
          text_box({200.f, 50.f}),
          look_up_box({500.f, 300.f}),
          sf_userin(font, ""),
          sf_lookup_result(font, ""),
          sf_lookup_info(font, ""),
          too_many_patients_label(font, "", 16),
          sf_info(font,
                  "Type a number to search for that ID\n"
                  "Press 'D' to search for a doctor by ID\n"
                  "Press 'P' to search for a patient by ID*\n"
                  "Click the play button to simulate time passing\n"
                  "Press 'V' to view the hospital visualization\n"
                  "*Note that patients can only be searched for after \n    assignment to a doctor",
                  20),
          event_texts{
              sf::Text(font, "", 12),
              sf::Text(font, "", 12),
              sf::Text(font, "", 12),
              sf::Text(font, "", 12),
              sf::Text(font, "", 12),
              sf::Text(font, "", 12),
              sf::Text(font, "", 12),
              sf::Text(font, "", 12)},
          room_labels{
              sf::Text(font, "Room 1", 14),
              sf::Text(font, "Room 2", 14),
              sf::Text(font, "Room 3", 14),
              sf::Text(font, "Room 4", 14),
              sf::Text(font, "Room 5", 14),
              sf::Text(font, "Room 6", 14),
              sf::Text(font, "Room 7", 14),
              sf::Text(font, "Room 8", 14)},
          v_info_text(font, "Visualization of hospital\n"
            "Press 'v' to return to overview", 20),
          v_wait_room_text(font, "Patient waiting room", 20),
          v_doc_room_text(font, "Doctor break room", 20)
    {
        // play button triangle
        play_button_triangle.rotate(sf::degrees(90));
        play_button_triangle.setPosition({WINDOW_WIDTH / 2.f + 10.f, WINDOW_HEIGHT * .95f});
        play_button_triangle.setFillColor(sf::Color(0, 255, 0));

        // play button
        play_button.setPosition({WINDOW_WIDTH / 2.f - 15.f, WINDOW_HEIGHT * .95f - 5.f});
        play_button.setFillColor(sf::Color::White);
        play_button.setOutlineColor(sf::Color::Black);
        play_button.setOutlineThickness(2.f);

        too_many_patients_button.setPosition({20.f, WINDOW_HEIGHT - 66.f});
        too_many_patients_button.setFillColor(sf::Color(235, 235, 235));
        too_many_patients_button.setOutlineColor(sf::Color::Black);
        too_many_patients_button.setOutlineThickness(2.f);
        too_many_patients_label.setPosition({28.f, WINDOW_HEIGHT - 60.f});
        too_many_patients_label.setFillColor(sf::Color::Black);
        setTooManyPatientsMode(false);

        // user text input box
        text_box.setPosition({20.f, 20.f});
        text_box.setFillColor(sf::Color::White);
        text_box.setOutlineColor(sf::Color::Black);
        text_box.setOutlineThickness(2.f);

        // lookup result box
        look_up_box.setPosition({10.f, 10.f});
        look_up_box.setFillColor(sf::Color::White);
        look_up_box.setOutlineColor(sf::Color::Black);
        look_up_box.setOutlineThickness(2.f);

        // texts
        sf_userin.setPosition({20.f, 20.f});
        sf_userin.setFillColor(sf::Color::Black);

        sf_lookup_result.setPosition({20.f, 80.f});
        sf_lookup_result.setFillColor(sf::Color::Black);

        sf_lookup_info.setPosition({20.f, 110.f});
        sf_lookup_info.setFillColor(sf::Color::Black);

        sf_time.setPosition({WINDOW_WIDTH / 2.f - 75.f, WINDOW_HEIGHT * .90f - 25.f});
        sf_time.setFillColor(sf::Color::Black);
        setTime(startTime);

        sf_info.setPosition({20.f, 350.f});
        sf_info.setFillColor(sf::Color::Black);

        for (std::size_t i = 0; i < event_boxes.size(); ++i) {
            const float x = 620.f + static_cast<float>(i % 2) * 320.f;
            const float y = 12.f + static_cast<float>(i / 2) * 155.f;
            event_boxes[i].setSize({306.f, 145.f});
            event_boxes[i].setPosition({x, y});
            event_boxes[i].setFillColor(sf::Color::White);
            event_boxes[i].setOutlineColor(sf::Color::Black);
            event_boxes[i].setOutlineThickness(1.f);
            event_texts[i].setPosition({x + 8.f, y + 6.f});
            event_texts[i].setFillColor(sf::Color::Black);
            setTimestepEventText(i, "None");
        }


        // ================= VISUAL PAGE =====================
        // text
        v_info_text.setPosition({2.f, 2.f});
        v_info_text.setFillColor(sf::Color::Black);

        v_wait_room_text.setPosition({20.f, 60.f});
        v_wait_room_text.setFillColor(sf::Color::Black);
        v_doc_room_text.setPosition({20.f, 460.f});
        v_doc_room_text.setFillColor(sf::Color::Black);

        // walls & rooms
        for(std::size_t i = 0; i < v_rooms.size(); ++i){
            v_rooms[i].setOutlineColor(sf::Color::Black);
            v_rooms[i].setOutlineThickness(5.f);
            v_rooms[i].setFillColor(sf::Color(255, 255, 255));
        }
        
        v_rooms[0].setSize({400.f, 0.f});
        v_rooms[0].setPosition({0.f, 450.f});

        v_rooms[1].setSize({1280.f, 0.f});
        v_rooms[1].setPosition({0.f, 620.f});
        
        for(int i = 2; i < 6; i++){
            v_rooms[i].setSize({150.f, 240.f});
            v_rooms[i].setPosition({680.f + (i-2)*150.f, 0.f});

            v_rooms[i+4].setSize({150.f, 240.f});
            v_rooms[i+4].setPosition({680.f + (i-2)*150.f, 375.f});
        }

        for (std::size_t room = 0; room < room_labels.size(); ++room) {
            const float x = 680.f + static_cast<float>(room % 4) * 150.f;
            const float y = room < 4 ? 0.f : 375.f;
            room_labels[room].setPosition({x + 5.f, y + 3.f});
            room_labels[room].setFillColor(sf::Color::Black);
        }
    }

    // sf::Text keeps a reference to the font, so this object must not be copied or moved.
    HospitalUI(const HospitalUI&) = delete;
    HospitalUI& operator=(const HospitalUI&) = delete;

    // ---------- state updates ----------
    void setTime(int hour)                       { sf_time.setString("Time: " + std::to_string(hour) + ":00"); }
    void setUserInput(const std::string& s)      { sf_userin.setString(s); }
    void setLookupResult(const std::string& s)   { sf_lookup_result.setString(s); }
    void setLookupInfo(const std::string& s)     { sf_lookup_info.setString(s); }
    void setTooManyPatientsMode(bool enabled)
    {
        too_many_patients_label.setString(
            std::string("Too many patients mode: ") + (enabled ? "ON" : "OFF"));
        too_many_patients_button.setFillColor(
            enabled ? sf::Color(170, 235, 170) : sf::Color(235, 235, 235));
    }

    void setTimestepEventText(std::size_t index, const std::string& text)
    {
        static constexpr std::array<const char*, 8> titles{
            "New patients",
            "Doctors starting shifts",
            "Doctors ending shifts",
            "Patients waiting after assignments",
            "Doctor-patient assignments",
            "Healed and discharged",
            "Critical patients",
            "Patients who died"};
        if (index >= event_texts.size()) {
            throw std::out_of_range("Invalid timestep event panel index");
        }
        event_texts[index].setString(std::string(titles[index]) + ":\n" + wrapText(text));
    }

    void setTimestepEventIds(std::size_t index, const std::vector<int>& ids)
    {
        setTimestepEventText(index, formatIds(ids));
    }

    void setTimestepAssignments(
        std::size_t index,
        const std::vector<std::pair<int, int>>& assignments)
    {
        setTimestepEventText(index, formatAssignments(assignments));
    }

    // ---------- input helpers ----------
    bool playButtonClicked(sf::Vector2f worldPos) const
    {
        return play_button.getGlobalBounds().contains(worldPos);
    }

    bool tooManyPatientsButtonClicked(sf::Vector2f worldPos) const
    {
        return too_many_patients_button.getGlobalBounds().contains(worldPos);
    }

    template <typename Roster>
    void updateWaitingRoomVisuals(
        VisualHashTable& visuals,
        const Roster& actors,
        const std::vector<int>& entering_ids) const
    {
        updateRosterVisuals(visuals, actors, 100.f, 400.f, entering_ids);
    }

    template <typename Roster>
    void updateBreakRoomVisuals(
        VisualHashTable& visuals,
        const Roster& actors,
        const std::vector<int>& entering_ids) const
    {
        updateRosterVisuals(visuals, actors, 480.f, 650.f, entering_ids);
    }

    void animateToTreatmentRoom(
        VisualHashTable& visuals,
        int id,
        const VisualInfo& origin,
        std::size_t room_index,
        int position,
        float y_offset = 0.f) const
    {
        const sf::Vector2f target = treatmentRoomPosition(room_index, position, y_offset);

        if (origin.moving) {
            visuals.insertAnimatedVia(
                id,
                origin,
                origin.target_x,
                origin.target_y,
                target.x,
                target.y);
        } else {
            visuals.insertAnimated(id, origin, target.x, target.y);
        }
    }

    sf::Vector2f treatmentRoomPosition(
        std::size_t room_index,
        int position,
        float y_offset = 0.f) const
    {
        const float room_x = 680.f + static_cast<float>(room_index % 4) * 150.f;
        const float room_y = room_index < 4 ? 0.f : 375.f;
        return {
            room_x + 7.f + static_cast<float>(position % 3) * 48.f,
            room_y + 18.f + static_cast<float>(position / 3) * 70.f + y_offset};
    }

    void animateExit(VisualHashTable& visuals, int id, const VisualInfo& origin) const
    {
        constexpr float exit_x = WINDOW_WIDTH + 40.f;
        constexpr float exit_y = WINDOW_HEIGHT / 2.f - 20.f;

        if (origin.moving) {
            visuals.insertAnimatedVia(
                id,
                origin,
                origin.target_x,
                origin.target_y,
                exit_x,
                exit_y,
                true);
        } else {
            visuals.insertAnimated(id, origin, exit_x, exit_y, true);
        }
    }

    // ---------- drawing ----------
    void draw(sf::RenderWindow& window, bool visual_mode, VisualHashTable& doctor_visuals, VisualHashTable& patient_visuals)
    {
        window.clear(sf::Color::White);

        // play button
        window.draw(play_button);
        window.draw(play_button_triangle);

        // time
        window.draw(sf_time);

        if(!visual_mode){
            // too many patients button
            window.draw(too_many_patients_button);
            window.draw(too_many_patients_label);

            // search results
            window.draw(look_up_box);
            window.draw(sf_lookup_result);
            window.draw(sf_lookup_info);

            // search box
            window.draw(text_box);
            window.draw(sf_userin);

            // info text
            window.draw(sf_info);

            for (std::size_t i = 0; i < event_boxes.size(); ++i) {
                window.draw(event_boxes[i]);
                window.draw(event_texts[i]);
            }
        } else { // visual mode
            //text
            window.draw(v_info_text);
            window.draw(v_wait_room_text);
            window.draw(v_doc_room_text);

            for(std::size_t i = 0; i < v_rooms.size(); ++i){
                window.draw(v_rooms[i]);
            }

            for (const auto& room_label : room_labels) {
                window.draw(room_label);
            }

            for (const auto& bucket : patient_visuals.getBuckets()) {
                for (const auto& entry : bucket) {

                    sf::CircleShape patient(20.f);

                    patient.setFillColor(sf::Color::Red);

                    patient.setPosition({
                        static_cast<float>(entry.info.x),
                        static_cast<float>(entry.info.y)
                    });

                    window.draw(patient);
                      sf::Text idText(font, std::to_string(entry.id), 14);

                    idText.setFillColor(sf::Color::White);

                    idText.setPosition(
                        sf::Vector2f(
                            static_cast<float>(entry.info.x) + 12.f,
                            static_cast<float>(entry.info.y) + 10.f
                        )
                    );

                    window.draw(idText);

                }
            }

            for (const auto& bucket : doctor_visuals.getBuckets()) {
                for (const auto& entry : bucket) {

                    sf::CircleShape doctor(20.f);

                    doctor.setFillColor(sf::Color::Blue);

                    doctor.setPosition({
                        static_cast<float>(entry.info.x),
                        static_cast<float>(entry.info.y)
                    });

                    window.draw(doctor);
                      sf::Text idText(font, std::to_string(entry.id), 14);

                    idText.setFillColor(sf::Color::White);

                    idText.setPosition(
                        sf::Vector2f(
                            static_cast<float>(entry.info.x) + 12.f,
                            static_cast<float>(entry.info.y) + 10.f
                        )
                    );

                    window.draw(idText);

                }
            }

        }

        window.display();
    }


    void buttonTyped(sf::Keyboard::Key key, std::string& userinput, bool& doctor_lookup, bool& visual_mode)
    {
        switch(key){
            case sf::Keyboard::Key::Num1:
                userinput.append("1");
                break;
            case sf::Keyboard::Key::Num2:
                userinput.append("2");
                break;
            case sf::Keyboard::Key::Num3:
                userinput.append("3");
                break;
            case sf::Keyboard::Key::Num4:
                userinput.append("4");
                break;
            case sf::Keyboard::Key::Num5:
                userinput.append("5");
                break;
            case sf::Keyboard::Key::Num6:
                userinput.append("6");
                break;
            case sf::Keyboard::Key::Num7:
                userinput.append("7");
                break;
            case sf::Keyboard::Key::Num8:
                userinput.append("8");
                break;
            case sf::Keyboard::Key::Num9:
                userinput.append("9");
                break;
            case sf::Keyboard::Key::Num0:
                userinput.append("0");  
                break;
            case sf::Keyboard::Key::Backspace:
                if (!userinput.empty()) {
                    userinput.pop_back();
                }
                break;
            case sf::Keyboard::Key::D:
                doctor_lookup = true;
                break;
            case sf::Keyboard::Key::P:
                doctor_lookup = false;
                break;
            case sf::Keyboard::Key::V:
                visual_mode = !visual_mode;
                break;
            default:
                break;   
            }

            if(userinput.length() > 3){
                userinput = userinput.substr(0, 3);
            }
    }

private:
    static std::string formatIds(const std::vector<int>& ids)
    {
        if (ids.empty()) {
            return "None";
        }

        std::string result;
        for (const int id : ids) {
            if (!result.empty()) {
                result += ", ";
            }
            result += std::to_string(id);
        }
        return result;
    }

    static std::string formatAssignments(
        const std::vector<std::pair<int, int>>& assignments)
    {
        if (assignments.empty()) {
            return "None";
        }

        std::string result;
        for (const auto& [doctor_id, patient_id] : assignments) {
            if (!result.empty()) {
                result += ", ";
            }
            result += "D" + std::to_string(doctor_id) + "-P" + std::to_string(patient_id);
        }
        return result;
    }

    template <typename Roster>
    void updateRosterVisuals(
        VisualHashTable& visuals,
        Roster actors,
        float first_y,
        float max_y,
        const std::vector<int>& entering_ids) const
    {
        visuals.clear();
        float x = 25.f;
        float y = first_y;
        while (!actors.empty()) {
            const int id = actors.top().id;
            actors.pop();
            visuals.insert(id, {x, y});
            if (x >= 570.f) {
                if (y >= max_y) {
                    break;
                }
                x = 25.f;
                y += 50.f;
            } else {
                x += 50.f;
            }
        }

        for (const int id : entering_ids) {
            const VisualInfo* current = visuals.find(id);
            if (current == nullptr || current->moving) {
                continue;
            }

            const VisualInfo destination = *current;
            visuals.insertAnimated(
                id,
                VisualInfo{-40.f, destination.y},
                destination.x,
                destination.y);
        }
    }

    static std::string wrapText(const std::string& text)
    {
        constexpr std::size_t maxLineLength = 39;
        std::string wrapped;
        std::string line;
        std::size_t wordStart = 0;
        while (wordStart < text.size()) {
            while (wordStart < text.size() && text[wordStart] == ' ') {
                ++wordStart;
            }
            if (wordStart == text.size()) {
                break;
            }
            const std::size_t wordEnd = text.find(' ', wordStart);
            const std::string word = text.substr(
                wordStart,
                wordEnd == std::string::npos ? std::string::npos : wordEnd - wordStart);
            if (!line.empty() && line.size() + 1 + word.size() > maxLineLength) {
                if (!wrapped.empty()) {
                    wrapped += '\n';
                }
                wrapped += line;
                line.clear();
            }
            if (!line.empty()) {
                line += ' ';
            }
            line += word;
            if (wordEnd == std::string::npos) {
                break;
            }
            wordStart = wordEnd + 1;
        }
        if (!line.empty()) {
            if (!wrapped.empty()) {
                wrapped += '\n';
            }
            wrapped += line;
        }
        return wrapped;
    }

    static sf::Font loadFont(const std::string& path)
    {
        sf::Font f;
        if (!f.openFromFile(path))
            throw std::runtime_error("Error opening font: " + path);
        return f;
    }

    // NOTE: font must be declared first so it is constructed before the texts.
    sf::Font font;

    sf::CircleShape    play_button_triangle;
    sf::RectangleShape play_button;

    sf::Text sf_time;

    sf::RectangleShape too_many_patients_button;
    sf::RectangleShape text_box;
    sf::RectangleShape look_up_box;

    sf::Text sf_userin;
    sf::Text sf_lookup_result;
    sf::Text sf_lookup_info;
    sf::Text too_many_patients_label;
    sf::Text sf_info;
    
    std::array<sf::Text, 8> event_texts;
    std::array<sf::RectangleShape, 8> event_boxes;


    // page 2 visuals
    std::array<sf::RectangleShape, 10> v_rooms;
    std::array<sf::Text, 8> room_labels;

    std::vector<sf::CircleShape> v_doctors;
    std::vector<sf::CircleShape> v_doc_ids;
    std::vector<sf::CircleShape> v_patients;
    std::vector<sf::CircleShape> v_pat_ids;

    // page 2 text
    sf::Text v_info_text;
    sf::Text v_wait_room_text;
    sf::Text v_doc_room_text;
};

#endif // GRAPHICS_HPP
