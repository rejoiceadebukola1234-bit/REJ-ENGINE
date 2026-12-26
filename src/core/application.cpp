Logger::info(
    "Total frames: " +
    std::to_string(frame_stats_.total_frames())
);

Logger::info(
    "Current FPS: " +
    std::to_string(frame_stats_.fps())
);

Logger::info(
    "Average FPS: " +
    std::to_string(frame_stats_.average_fps())
);

Logger::info(
    "Minimum FPS: " +
    std::to_string(frame_stats_.minimum_fps())
);

Logger::info(
    "Maximum FPS: " +
    std::to_string(frame_stats_.maximum_fps())
);

Logger::info(
    "Average frame time: " +
    std::to_string(frame_stats_.average_frame_time() * 1000.0) +
    " ms"
);