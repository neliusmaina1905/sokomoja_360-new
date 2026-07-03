// models/VerificationToken.js

import mongoose from 'mongoose'

const VerificationTokenSchema = new mongoose.Schema({
  user: {
    type: mongoose.Schema.Types.ObjectId,
    ref: 'User',
    unique: true,
    required: true
  },
  token: {
    type: String,
    required: true
  },
  createdAt: {
    type: Date,
    default: Date.now,
    // Documents will auto-delete 24 hours after createdAt
    expires: 60 * 60 * 24
  }
})

// Prevent model recompilation in dev/hot-reload
const VerificationToken =
  mongoose.models.VerificationToken ||
  mongoose.model('VerificationToken', VerificationTokenSchema)

export default VerificationToken
