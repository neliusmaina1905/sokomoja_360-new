// models/BusinessPermit.js
import mongoose from 'mongoose';
const { Schema } = mongoose;

const BusinessPermitSchema = new Schema({
  county:        { type: String, required: true },
  businessName:  { type: String, required: true },
  permitType:    { type: String, required: true }, // e.g. “Trading”, “Construction”
  applicantName: { type: String, required: true },
  amount:        { type: Number, required: true },
  documents:     [{ filename: String, url: String }],
  status:        { type: String, enum: ['draft','submitted','approved','rejected'], default: 'draft' },
  validUntil:    { type: Date },  // for renewals
  createdBy:     { type: Schema.Types.ObjectId, ref: 'User', required: true },
}, { timestamps: true });

export default mongoose.models.BusinessPermit 
  || mongoose.model('BusinessPermit', BusinessPermitSchema);
