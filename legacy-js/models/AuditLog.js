// models/AuditLog.js

import mongoose from 'mongoose'

const AuditLogSchema = new mongoose.Schema({
  actor: {
    type: mongoose.Schema.Types.ObjectId,
    ref: 'User',
    required: true,
  },
  action: {
    type: String,
    required: true,
  },
  targetId: {
    type: String,
    default: null,
  },
  details: {
    type: mongoose.Schema.Types.Mixed,
    default: {},
  },
  occurredAt: {
    type: Date,
    default: () => new Date(),
  },
})

export default mongoose.models.AuditLog ||
  mongoose.model('AuditLog', AuditLogSchema)
