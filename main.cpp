#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <vector>
#include <string>
#include <utility>

#include "doctor.hpp"
#include "BTree.h"
#include "BTree.cpp"
#include "graphics.hpp"
#include <queue>
#include "patient.hpp"
#include "queue.hpp"
#include "hashtable.hpp"

//std namespaces
using namespace std;
using std::vector;
using std::optional;

//sf namespaces
using sf::RenderWindow;
using sf::VideoMode;
using sf::Vector2i;
using sf::Vector2f;
using sf::Event;

int main()
{
    // initialize variables
    string userinput = "";
    bool doctor_lookup = true;
    bool user_in_changed = true; // see if user input has changed to see if lookup needs to be performed
    bool too_many_patients_mode = false;
    bool visual_mode = false;
    int time = 7; // hr of the day

    BTree<doctor> doctor_tree{10};
    BTree<patient> patient_tree{10};

    queue<patient> incoming_patients;
    vector<doctor> off_duty_doctors;
    vector<patient> worsening_patients;
    
    priority_queue< patient,vector<patient>,PatientPriority> waiting_room;
    priority_queue< doctor,vector<doctor>,DoctorPriority> available_doctors;

    VisualHashTable doctor_visuals;
    VisualHashTable patient_visuals;
    
    
    load_patients(incoming_patients);
    load_doctors(doctor_tree, off_duty_doctors);

    initialize_doctor_availability(available_doctors, off_duty_doctors, time);
    
    //720p
    RenderWindow window(VideoMode({HospitalUI::WINDOW_WIDTH, HospitalUI::WINDOW_HEIGHT}), "Nota Hospital");
    window.setPosition({1200, 50});

    HospitalUI ui("DejaVuSans.ttf", time);

    
    // ========================= EVENT LOOP =========================
    while (window.isOpen())
    {
        while (const optional event = window.pollEvent())
        {
            if (event->is<Event::Closed>()){
                window.close();
                break;
            }
            
            if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                ui.buttonTyped(keyPressed->code, userinput, doctor_lookup, visual_mode);

                ui.setUserInput(userinput);
                user_in_changed = true;
            }

            //next iteration of insertion sort -> click the play button
            if (const auto* mouseClick = event->getIf<Event::MouseButtonPressed>()){ // mouse clicked
            if (mouseClick->button == sf::Mouse::Button::Left){
                Vector2i pixelPos(mouseClick->position.x, mouseClick->position.y);
                Vector2f worldPos = window.mapPixelToCoords(pixelPos);
            
                if (ui.tooManyPatientsButtonClicked(worldPos)) {
                    too_many_patients_mode = !too_many_patients_mode;
                    ui.setTooManyPatientsMode(too_many_patients_mode);
                } else if (ui.playButtonClicked(worldPos)) { // play button clicked
                    TimestepEvents events;
                    user_in_changed = true;

                    patient_visuals.snapAnimations();
                    doctor_visuals.snapAnimations();
                    const VisualHashTable previous_patient_visuals = patient_visuals;
                    const VisualHashTable previous_doctor_visuals = doctor_visuals;
                    vector<pair<int, int>> previous_active_assignments;
                    patient_tree.forEach([&](patient& current_patient) {
                        if (current_patient.docID != -1) {
                            previous_active_assignments.emplace_back(
                                current_patient.id,
                                current_patient.docID);
                        }
                    });

                    // TIMESTEP
                    time = (time + 1) % 24;
                    ui.setTime(time);

                    new_patients(
                        waiting_room,
                        incoming_patients,
                        events.new_patient_ids,
                        too_many_patients_mode);

                    update_doctor_availability(available_doctors, off_duty_doctors, doctor_tree, waiting_room, patient_tree, time, events);
                        // update patients in treatment
                    update_patients_in_treatment(patient_tree, doctor_tree, available_doctors, events);

                    vector<int> patients_entering_waiting_room = events.new_patient_ids;
                    vector<int> doctors_entering_break_room = events.arriving_doctor_ids;
                    for (const auto& [patient_id, doctor_id] : previous_active_assignments) {
                        const bool doctor_departing = find(
                            events.departing_doctor_ids.begin(),
                            events.departing_doctor_ids.end(),
                            doctor_id) != events.departing_doctor_ids.end();
                        const bool patient_discharged = find(
                            events.discharged_patient_ids.begin(),
                            events.discharged_patient_ids.end(),
                            patient_id) != events.discharged_patient_ids.end();

                        if (doctor_departing) {
                            patients_entering_waiting_room.push_back(patient_id);
                        }
                        if (patient_discharged && !doctor_departing) {
                            doctors_entering_break_room.push_back(doctor_id);
                        }
                    }

                    ui.updateWaitingRoomVisuals(
                        patient_visuals,
                        waiting_room,
                        patients_entering_waiting_room);
                    ui.updateBreakRoomVisuals(
                        doctor_visuals,
                        available_doctors,
                        doctors_entering_break_room);

                    patient newPat = patient("","","",0,0); // assign doctors to patients
                    doctor newDoc = doctor("","","",0,0,0,0);
                    array<int, 8> room_occupancy{};
                    patient_tree.forEach([&](patient& current_patient) {
                        if (current_patient.room >= 1 && current_patient.room <= 8) {
                            ++room_occupancy[static_cast<size_t>(current_patient.room - 1)];
                        }
                    });

                    while (waiting_room.size() > 0 && available_doctors.size() > 0) {
                        newPat = waiting_room.top();
                        newDoc = available_doctors.top();
                        newPat.docID = newDoc.id;
                        newDoc.patID = newPat.id;
                        const auto least_occupied_room = min_element(
                            room_occupancy.begin(),
                            room_occupancy.end());
                        const size_t room_index = static_cast<size_t>(
                            least_occupied_room - room_occupancy.begin());
                        newPat.room = static_cast<int>(room_index + 1);
                        ++room_occupancy[room_index];
                        events.doctor_patient_assignments.emplace_back(newDoc.id, newPat.id);
                        //patient_visuals.remove(newPat.id);
                        //doctor_visuals.remove(newDoc.id);
                        patient_tree.insert(newPat.id, newPat);
                        waiting_room.pop();
                        doctor_tree.insert(newDoc.id, newDoc);
                        available_doctors.pop();
                    }

                    while (waiting_room.size() > 0) { // patients remaining in waiting room have conditions worsen
                        newPat = waiting_room.top();
                        waiting_room.pop();
                        events.waiting_patient_ids.push_back(newPat.id);

                        newPat.condition += 1;
                        if(newPat.condition == 10 || newPat.condition == 11){
                            events.critical_patient_ids.push_back(newPat.id);
                            //cout << "Patient " << newPat.id << " has worsened to critical condition." << endl;
                        }
                        if(newPat.condition == 12){
                            events.deceased_patient_ids.push_back(newPat.id);
                            //cout << "Patient " << newPat.id << " has died due to worsening condition." << endl;
                        } else {
                            worsening_patients.push_back(newPat);
                        }
                    }
                    while (worsening_patients.size() > 0) { // add worsening patients back to waiting room
                        newPat = worsening_patients.back();
                        worsening_patients.pop_back();
                        waiting_room.push(newPat);
                    }

                    ui.setTimestepEventIds(0, events.new_patient_ids);
                    ui.setTimestepEventIds(1, events.arriving_doctor_ids);
                    ui.setTimestepEventIds(2, events.departing_doctor_ids);
                    ui.setTimestepEventIds(3, events.waiting_patient_ids);
                    ui.setTimestepAssignments(4, events.doctor_patient_assignments);
                    ui.setTimestepEventIds(5, events.discharged_patient_ids);
                    ui.setTimestepEventIds(6, events.critical_patient_ids);
                    ui.setTimestepEventIds(7, events.deceased_patient_ids);

                    array<int, 8> room_positions{};
                    patient_tree.forEach([&](patient& current_patient) {
                        if (current_patient.room < 1 || current_patient.room > 8) {
                            return;
                        }

                        const size_t room_index = static_cast<size_t>(current_patient.room - 1);
                        const int position = room_positions[room_index]++;
                        const auto assignment = find_if(
                            events.doctor_patient_assignments.begin(),
                            events.doctor_patient_assignments.end(),
                            [&](const pair<int, int>& pair) {
                                return pair.second == current_patient.id;
                            });

                        if (assignment != events.doctor_patient_assignments.end()) {
                            const VisualInfo* patient_start = patient_visuals.find(current_patient.id);
                            const VisualInfo patient_origin = patient_start != nullptr
                                ? *patient_start
                                : VisualInfo{25.f, 100.f};
                            ui.animateToTreatmentRoom(
                                patient_visuals,
                                current_patient.id,
                                patient_origin,
                                room_index,
                                position);

                            if (const optional<doctor> assigned_doctor = doctor_tree.search(current_patient.docID)) {
                                const VisualInfo* doctor_start = doctor_visuals.find(assigned_doctor->id);
                                const VisualInfo doctor_origin = doctor_start != nullptr
                                    ? *doctor_start
                                    : VisualInfo{25.f, 480.f};
                                ui.animateToTreatmentRoom(
                                    doctor_visuals,
                                    assigned_doctor->id,
                                    doctor_origin,
                                    room_index,
                                    position,
                                    36.f);
                            }
                        } else {
                            const sf::Vector2f position_in_room =
                                ui.treatmentRoomPosition(room_index, position);
                            patient_visuals.insert(
                                current_patient.id,
                                {position_in_room.x, position_in_room.y});
                            if (const optional<doctor> assigned_doctor = doctor_tree.search(current_patient.docID)) {
                                doctor_visuals.insert(
                                    assigned_doctor->id,
                                    {position_in_room.x, position_in_room.y + 36.f});
                            }
                        }
                    });

                    for (const int patient_id : events.discharged_patient_ids) {
                        if (const VisualInfo* origin = previous_patient_visuals.find(patient_id)) {
                            ui.animateExit(patient_visuals, patient_id, *origin);
                        }
                    }

                    for (const int patient_id : events.deceased_patient_ids) {
                        if (const VisualInfo* origin = patient_visuals.find(patient_id)) {
                            ui.animateExit(patient_visuals, patient_id, *origin);
                        }
                    }

                    for (const int doctor_id : events.departing_doctor_ids) {
                        const auto assigned_now = find_if(
                            events.doctor_patient_assignments.begin(),
                            events.doctor_patient_assignments.end(),
                            [&](const pair<int, int>& assignment) {
                                return assignment.first == doctor_id;
                            });
                        if (assigned_now == events.doctor_patient_assignments.end()) {
                            if (const VisualInfo* origin = previous_doctor_visuals.find(doctor_id)) {
                                ui.animateExit(doctor_visuals, doctor_id, *origin);
                            }
                        }
                    }

                }
            }}

            
        }


        // Perform lookup
        if(user_in_changed){
            if (doctor_lookup) {
                std::optional<doctor> found_doctor;
                if (!userinput.empty()) {
                    found_doctor = doctor_tree.search(std::stoi(userinput));
                }
                if (found_doctor) {
                    ui.setLookupResult(found_doctor ? "Doctor Found" : "Doctor Not Found");
                    ui.setLookupInfo(found_doctor ? found_doctor->print() : "");
                } else {
                    ui.setLookupResult("Doctor Not Found");
                    ui.setLookupInfo("");
                }
            } else { // patient lookup
                std::optional<patient> found_patient;
                if (!userinput.empty()) {
                    found_patient = patient_tree.search(std::stoi(userinput));
                }
                if (found_patient) {
                    ui.setLookupResult(found_patient ? "Patient Found" : "Patient Not Found");
                    ui.setLookupInfo(found_patient ? found_patient->print() : "");
                } else { 
                    ui.setLookupResult("Patient Not Found");
                    ui.setLookupInfo("");
                }
            }

            user_in_changed = false;
        }

        // draw the UI
        patient_visuals.advanceAnimations();
        doctor_visuals.advanceAnimations();
        ui.draw(window, visual_mode, doctor_visuals, patient_visuals);
    }
}
