// models/Video.js

import mongoose from 'mongoose'

const VideoSchema = new mongoose.Schema(
  {
    creator: { type: mongoose.Schema.Types.ObjectId, ref: 'User', required: true },
    creatorHandle: { type: String, required: true },
    videoUrl: { type: String, required: true },
    thumbnailUrl: { type: String },
    description: { type: String, default: '' },
    tags: { type: [String], default: [] },
  },
  { timestamps: true }
)

export default mongoose.models.Video || mongoose.model('Video', VideoSchema)
