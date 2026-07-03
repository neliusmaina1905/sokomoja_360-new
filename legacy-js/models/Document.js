// models/Document.js
import mongoose from 'mongoose'

const DocumentSchema = new mongoose.Schema({
  seller: {
    type: mongoose.Schema.Types.ObjectId,
    ref: 'User',
    required: true,
  },
  url: {
    type: String,
    required: true,
  },
  type: {
    type: String,
    required: true,
  },
  uploadedAt: {
    type: Date,
    default: Date.now,
  },
})

export default mongoose.models.Document ||
  mongoose.model('Document', DocumentSchema)
